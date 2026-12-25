#include "fuzz/HostFloat.h"
#include <cfenv>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstring>

namespace {

constexpr uint32_t INEXACT = 1, BELOW_NORMAL = 2, TOO_LARGE = 4, DIVIDE_BY_ZERO = 8, INVALID = 16; // flags
enum Mode : uint32_t { EVEN, TO_ZERO, DOWN, UP, AWAY, DYNAMIC = 7 };
constexpr uint32_t NOT_A_NUMBER = 0x7fc00000;

float toFloat(uint32_t bits) {
	float value;
	std::memcpy(&value, &bits, sizeof value);
	return value;
}

uint32_t toBits(float value) {
	uint32_t bits;
	std::memcpy(&bits, &value, sizeof bits);
	return bits;
}

bool isSignaling(uint32_t bits) {
	return std::isnan(toFloat(bits)) && !(bits & 0x400000);
}

// Hardware has no mode that rounds halfway cases away from zero, so that one needs more work
int hostMode(uint32_t mode) {
	const int modes[] = {FE_TONEAREST, FE_TOWARDZERO, FE_DOWNWARD, FE_UPWARD, FE_TONEAREST};
	return modes[mode];
}

// Volatile keeps the compiler from moving the work across changes of mode
template <typename Operation>
auto inMode(int mode, Operation operation) {
	fesetround(mode);
	volatile auto value = operation();
	fesetround(FE_TONEAREST);
	return value;
}

uint32_t raisedFlags() {
	const int raised = fetestexcept(FE_ALL_EXCEPT);
	return (raised & FE_INVALID ? INVALID : 0) | (raised & FE_DIVBYZERO ? DIVIDE_BY_ZERO : 0)
		| (raised & FE_OVERFLOW ? TOO_LARGE : 0) | (raised & FE_INEXACT ? INEXACT : 0);
}

// Hardware differs in when it reports underflow. RISC-V does if the result is below the normal
// numbers, rounded as if there were no limit on the exponent. The exact result is between low and high.
bool underflows(float rounded, double low, double high, uint32_t mode) {
	if (std::fabs(rounded) != FLT_MIN) return std::fabs(rounded) < FLT_MIN;
	uint64_t bits;
	std::memcpy(&bits, &low, sizeof bits);
	double odd = bits & 1 ? low : high; // still knows that it was not exact
	float scaled = inMode(hostMode(mode), [&] {
		volatile double x = odd;
		return (float)(x * 0x1p64);
	});
	return std::fabs(scaled) < FLT_MIN * 0x1p64f;
}

// `single` does the operation on floats, and `wide` does the same on doubles
template <typename Single, typename Wide>
HostResult calculate(uint32_t mode, Single single, Wide wide) {
	feclearexcept(FE_ALL_EXCEPT);
	float value = inMode(hostMode(mode), single);
	uint32_t flags = raisedFlags();
	if (std::isnan(value)) return {NOT_A_NUMBER, flags};
	if (flags & INEXACT) {
		const double low = inMode(FE_DOWNWARD, wide), high = inMode(FE_UPWARD, wide);
		if (mode == AWAY && low == high) {
			const float toward = inMode(FE_TOWARDZERO, single);
			const float away = std::nextafter(toward, std::copysign(INFINITY, toward));
			if (low - toward == away - low) value = away;
		}
		if (underflows(value, low, high, mode)) flags |= BELOW_NORMAL;
	}
	return {toBits(value), flags};
}

// Runs one instruction. Each method returns nothing if there is no such instruction.
class Operation {
public:
	Operation(uint32_t word, uint32_t integer, const uint32_t (&registers)[32], uint32_t frm)
		: opcode_(word & 127), funct3_(word >> 12 & 7), funct7_(word >> 25), rs2_(word >> 20 & 31),
		  integer_(integer), a_bits_(registers[word >> 15 & 31]), b_bits_(registers[rs2_]),
		  a_(toFloat(a_bits_)), b_(toFloat(b_bits_)), c_(toFloat(registers[word >> 27])),
		  mode_(funct3_ == DYNAMIC ? frm : funct3_) {}

	std::optional<HostResult> run() const {
		if (opcode_ != 0x53) return fused();
		switch (funct7_) {
			case 0x00:
			case 0x04:
			case 0x08:
			case 0x0c:
			case 0x2c: return arithmetic();
			case 0x10: return copySign();
			case 0x14: return minimumOrMaximum();
			case 0x50: return compare();
			case 0x60: return toInteger();
			case 0x68: return fromInteger();
			case 0x70: return moveOrClassify();
			case 0x78:
				if (rs2_ != 0 || funct3_ != 0) return {};
				return HostResult{integer_};
			default: return {};
		}
	}

private:
	const uint32_t opcode_, funct3_, funct7_, rs2_;
	const uint32_t integer_, a_bits_, b_bits_;
	const volatile float a_, b_, c_;
	const uint32_t mode_;

	std::optional<HostResult> fused() const {
		if (mode_ > AWAY || (funct7_ & 3) != 0) return {};
		const bool negate_product = opcode_ == 0x4b || opcode_ == 0x4f,
				   subtract = opcode_ == 0x47 || opcode_ == 0x4f;
		volatile float a = negate_product ? -a_ : a_, c = subtract ? -c_ : c_;
		HostResult result = calculate(
			mode_, [&] { return std::fma((float)a, (float)b_, (float)c); },
			[&] { return std::fma((double)a, (double)b_, (double)c); });
		// Not all hardware reports this one if c is NaN
		if ((std::isinf(a) && b_ == 0) || (a == 0 && std::isinf(b_))) result.flags |= INVALID;
		return result;
	}

	std::optional<HostResult> arithmetic() const {
		if (mode_ > AWAY) return {};
		switch (funct7_) {
			case 0x00:
				return calculate(mode_, [&] { return a_ + b_; }, [&] { return (double)a_ + (double)b_; });
			case 0x04:
				return calculate(mode_, [&] { return a_ - b_; }, [&] { return (double)a_ - (double)b_; });
			case 0x08:
				return calculate(mode_, [&] { return a_ * b_; }, [&] { return (double)a_ * (double)b_; });
			case 0x0c:
				return calculate(mode_, [&] { return a_ / b_; }, [&] { return (double)a_ / (double)b_; });
			default: break;
		}
		if (rs2_ != 0) return {};
		return calculate(mode_, [&] { return std::sqrt((float)a_); }, [&] { return std::sqrt((double)a_); });
	}

	std::optional<HostResult> copySign() const {
		switch (funct3_) {
			case 0: return HostResult{toBits(std::copysign(a_, b_))};
			case 1: return HostResult{toBits(std::copysign(a_, -b_))};
			case 2:
				return HostResult{
					toBits(std::copysign(a_, std::signbit(a_) != std::signbit(b_) ? -1.0f : 1.0f))};
			default: return {};
		}
	}

	std::optional<HostResult> minimumOrMaximum() const {
		if (funct3_ > 1) return {};
		HostResult result;
		if (isSignaling(a_bits_) || isSignaling(b_bits_)) result.flags = INVALID;
		const bool minimum = funct3_ == 0;
		const bool a_wins =
			minimum ? a_ < b_ || (a_ == b_ && std::signbit(a_)) : a_ > b_ || (a_ == b_ && !std::signbit(a_));
		if (std::isnan(a_) && std::isnan(b_)) result.value = NOT_A_NUMBER;
		else result.value = std::isnan(b_) || a_wins ? a_bits_ : b_bits_;
		return result;
	}

	std::optional<HostResult> compare() const {
		const bool unordered = std::isnan(a_) || std::isnan(b_);
		const bool signaling = isSignaling(a_bits_) || isSignaling(b_bits_);
		switch (funct3_) {
			case 0: return HostResult{a_ <= b_, unordered ? INVALID : 0u, true};
			case 1: return HostResult{a_ < b_, unordered ? INVALID : 0u, true};
			case 2: return HostResult{a_ == b_, signaling ? INVALID : 0u, true};
			default: return {};
		}
	}

	std::optional<HostResult> toInteger() const {
		if (mode_ > AWAY || rs2_ > 1) return {};
		double whole;
		if (mode_ == AWAY) whole = std::round((double)a_);
		else
			whole = inMode(hostMode(mode_), [&] {
				volatile double from = a_;
				return std::nearbyint(from);
			});

		const bool is_unsigned = rs2_ == 1;
		const double low = is_unsigned ? 0 : INT32_MIN, high = is_unsigned ? UINT32_MAX : INT32_MAX;
		if (std::isnan(a_) || whole > high)
			return HostResult{is_unsigned ? UINT32_MAX : INT32_MAX, INVALID, true};
		if (whole < low) return HostResult{is_unsigned ? 0 : 0x80000000, INVALID, true};
		return HostResult{(uint32_t)(int64_t)whole, whole != a_ ? INEXACT : 0u, true};
	}

	std::optional<HostResult> fromInteger() const {
		if (mode_ > AWAY || rs2_ > 1) return {};
		volatile double from = rs2_ == 1 ? (double)integer_ : (double)(int32_t)integer_;
		return calculate(mode_, [&] { return (float)from; }, [&] { return (double)from; });
	}

	std::optional<HostResult> moveOrClassify() const {
		if (rs2_ != 0 || funct3_ > 1) return {};
		return HostResult{funct3_ == 0 ? a_bits_ : 1u << kind(), 0, true};
	}

	// Which bit fclass sets: from negative infinity to positive infinity, and then NaN
	int kind() const {
		if (std::isnan(a_)) return isSignaling(a_bits_) ? 8 : 9;
		int size = std::isinf(a_) ? 0 : std::isnormal(a_) ? 1 : a_ != 0 ? 2 : 3;
		return std::signbit(a_) ? size : 7 - size;
	}
};

} // namespace

std::optional<HostResult> runOnHost(
	uint32_t word, uint32_t integer, const uint32_t (&registers)[32], uint32_t frm) {
	return Operation(word, integer, registers, frm).run();
}
