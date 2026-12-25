#include "isa/FloatingPoint.h"
#include <algorithm>
#include <cstring>
#include <utility>

namespace {

const uint32_t SIGN = 0x80000000, INFINITE = 0x7f800000, NOT_A_NUMBER = 0x7fc00000, LARGEST = 0x7f7fffff;
const int LOWEST_EXPONENT = -149; // of the last bit of the smallest numbers

bool isNan(uint32_t x) {
	return (x & ~SIGN) > INFINITE;
}
bool isSignalingNan(uint32_t x) {
	return isNan(x) && !(x & 0x00400000);
}
bool isInfinite(uint32_t x) {
	return (x & ~SIGN) == INFINITE;
}
bool isZero(uint32_t x) {
	return (x & ~SIGN) == 0;
}

// A positive number: bits * 2^exponent
struct Number {
	uint64_t bits;
	int exponent;
};

// Moves the highest bit that is set to position `top`
Number normalize(Number n, int top) {
	int shift = top - (63 - __builtin_clzll(n.bits));
	return {shift >= 0 ? n.bits << shift : n.bits >> -shift, n.exponent - shift};
}

// The size of a finite number that isn't zero, with 24 bits
Number unpack(uint32_t x) {
	int exponent = x >> 23 & 0xff;
	uint32_t fraction = x & 0x7fffff;
	if (exponent == 0) return normalize({fraction, LOWEST_EXPONENT}, 23);
	return {fraction | 0x800000, exponent - 150};
}

// Drops the lowest `count` bits, for count > 0
uint64_t dropBits(uint64_t bits, int count, bool negative, int rounding, bool &inexact) {
	if (count > 64) { // less than half, whatever it is
		bits = bits != 0;
		count = 64;
	}
	uint64_t kept = count < 64 ? bits >> count : 0;
	uint64_t dropped = count < 64 ? bits & ((1ull << count) - 1) : bits;
	uint64_t half = 1ull << (count - 1);
	inexact = dropped != 0;
	switch (rounding) {
		case ROUND_EVEN: return kept + (dropped > half || (dropped == half && (kept & 1)));
		case ROUND_DOWN: return kept + (negative && inexact);
		case ROUND_UP: return kept + (!negative && inexact);
		case ROUND_AWAY: return kept + (dropped >= half);
		default: return kept;
	}
}

// Rounds a number that isn't zero. If it is not exact, its lowest bit must be 1, and it must have
// more than 25 bits.
FloatResult pack(bool negative, Number n, int rounding) {
	const int extra = 40; // 64 - 24
	n = normalize(n, 63);
	uint32_t sign = negative ? SIGN : 0;
	bool inexact, unused;

	int exponent = std::max(n.exponent + extra, LOWEST_EXPONENT);
	uint64_t bits = dropBits(n.bits, exponent - n.exponent, negative, rounding, inexact);
	// Adding carries into the exponent by itself when rounding up reaches the next power of 2
	uint64_t result = ((uint64_t)(exponent - LOWEST_EXPONENT) << 23) + bits;
	if (result >= INFINITE) {
		bool to_infinity = rounding == ROUND_EVEN || rounding == ROUND_AWAY
			|| rounding == (negative ? ROUND_DOWN : ROUND_UP);
		return {(int32_t)(sign | (to_infinity ? INFINITE : LARGEST)), FLAG_OVERFLOW | FLAG_INEXACT};
	}

	int flags = inexact ? FLAG_INEXACT : 0;
	int below = LOWEST_EXPONENT - (n.exponent + extra); // how far this is below the normal numbers
	if (inexact && below > 0) {
		// It doesn't count as underflow if, with no limit on the exponent, it would have been
		// rounded up to a normal number
		bool reaches_normal = below == 1 && dropBits(n.bits, extra, negative, rounding, unused) == 1 << 24;
		if (!reaches_normal) flags |= FLAG_UNDERFLOW;
	}
	return {(int32_t)(sign | (uint32_t)result), flags};
}

FloatResult nanResult(bool invalid) {
	return {(int32_t)NOT_A_NUMBER, invalid ? FLAG_INVALID : 0};
}

// a * b + c, rounded once
FloatResult multiplyAdd(uint32_t a, uint32_t b, uint32_t c, int rounding) {
	bool undefined = (isInfinite(a) && isZero(b)) || (isZero(a) && isInfinite(b));
	if (undefined || isNan(a) || isNan(b) || isNan(c)) {
		return nanResult(undefined || isSignalingNan(a) || isSignalingNan(b) || isSignalingNan(c));
	}
	uint32_t sign = (a ^ b) & SIGN, sign_c = c & SIGN;
	if (isInfinite(a) || isInfinite(b)) {
		if (isInfinite(c) && sign != sign_c) return nanResult(true);
		return {(int32_t)(sign | INFINITE)};
	}
	if (isInfinite(c)) return {(int32_t)c};

	const uint32_t zero = rounding == ROUND_DOWN ? SIGN : 0; // from adding numbers that cancel out
	if (isZero(a) || isZero(b)) return {(int32_t)(isZero(c) ? (sign == sign_c ? c : zero) : c)};
	Number x = unpack(a), y = unpack(b);
	Number product = normalize({x.bits * y.bits, x.exponent + y.exponent}, 61);
	if (isZero(c)) return pack(sign, product, rounding);

	Number large = product, small = normalize(unpack(c), 61);
	if (small.exponent > large.exponent || (small.exponent == large.exponent && small.bits > large.bits)) {
		std::swap(large, small);
		std::swap(sign, sign_c);
	}
	// Line them up. Whatever is shifted out leaves a 1 in the lowest bit.
	int shift = large.exponent - small.exponent;
	uint64_t moved = shift < 64 ? small.bits >> shift : 0;
	if (shift >= 64 || moved << shift != small.bits) moved |= 1;
	uint64_t sum = sign == sign_c ? large.bits + moved : large.bits - moved;
	if (sum == 0) return {(int32_t)zero};
	return pack(sign, {sum, large.exponent}, rounding);
}

FloatResult divide(uint32_t a, uint32_t b, int rounding) {
	bool undefined = (isInfinite(a) && isInfinite(b)) || (isZero(a) && isZero(b));
	if (undefined || isNan(a) || isNan(b))
		return nanResult(undefined || isSignalingNan(a) || isSignalingNan(b));
	uint32_t sign = (a ^ b) & SIGN;
	if (isInfinite(a)) return {(int32_t)(sign | INFINITE)};
	if (isZero(b)) return {(int32_t)(sign | INFINITE), FLAG_DIVIDE_BY_ZERO};
	if (isZero(a) || isInfinite(b)) return {(int32_t)sign};
	Number x = normalize(unpack(a), 62), y = unpack(b);
	uint64_t quotient = x.bits / y.bits;
	if (x.bits % y.bits != 0) quotient |= 1;
	return pack(sign, {quotient, x.exponent - y.exponent}, rounding);
}

FloatResult squareRoot(uint32_t a, int rounding) {
	if (isNan(a)) return nanResult(isSignalingNan(a));
	if (isZero(a)) return {(int32_t)a};
	if (a & SIGN) return nanResult(true);
	if (isInfinite(a)) return {(int32_t)a};
	Number x = normalize(unpack(a), 61);
	if (x.exponent % 2 != 0) x = {x.bits << 1, x.exponent - 1};
	uint64_t root = 0;
	for (uint64_t bit = 1ull << 31; bit != 0; bit >>= 1) {
		if ((root | bit) * (root | bit) <= x.bits) root |= bit;
	}
	if (root * root != x.bits) root |= 1;
	return pack(false, {root, x.exponent / 2}, rounding);
}

// Numbers too large for an integer become the nearest one there is, and NaN the largest
FloatResult toInteger(uint32_t a, bool is_signed, int rounding) {
	const int64_t lowest = is_signed ? INT32_MIN : 0, highest = is_signed ? INT32_MAX : UINT32_MAX;
	bool negative = (a & SIGN) && !isNan(a);
	FloatResult out_of_range = {(int32_t)(uint32_t)(negative ? lowest : highest), FLAG_INVALID};
	if (isNan(a) || isInfinite(a)) return out_of_range;
	if (isZero(a)) return {0};

	Number n = unpack(a);
	if (n.exponent > 8) return out_of_range; // at least 2^32
	bool inexact = false;
	int64_t size =
		n.exponent >= 0 ? n.bits << n.exponent : dropBits(n.bits, -n.exponent, negative, rounding, inexact);
	int64_t value = negative ? -size : size;
	if (value < lowest || value > highest) return out_of_range;
	return {(int32_t)(uint32_t)value, inexact ? FLAG_INEXACT : 0};
}

FloatResult fromInteger(uint32_t a, bool is_signed, int rounding) {
	if (a == 0) return {0};
	bool negative = is_signed && (a & SIGN);
	return pack(negative, {negative ? 0 - a : a, 0}, rounding);
}

// Puts numbers in order. Both zeros are equal.
int64_t rank(uint32_t x) {
	int64_t size = x & ~SIGN;
	return x & SIGN ? -size : size;
}

FloatResult compare(OpCode op, uint32_t a, uint32_t b) {
	if (isNan(a) || isNan(b)) {
		return {0, op != OpCode::FEQ_S || isSignalingNan(a) || isSignalingNan(b) ? FLAG_INVALID : 0};
	}
	if (op == OpCode::FEQ_S) return {rank(a) == rank(b)};
	return {op == OpCode::FLT_S ? rank(a) < rank(b) : rank(a) <= rank(b)};
}

FloatResult smallerOrLarger(bool larger, uint32_t a, uint32_t b) {
	int flags = isSignalingNan(a) || isSignalingNan(b) ? FLAG_INVALID : 0;
	if (isNan(a) && isNan(b)) return {(int32_t)NOT_A_NUMBER, flags};
	if (isNan(a) || isNan(b)) return {(int32_t)(isNan(a) ? b : a), flags};
	if (rank(a) == rank(b)) return {(int32_t)(larger ? a & b : a | b), flags}; // -0 is below 0
	return {(int32_t)((rank(a) > rank(b)) == larger ? a : b), flags};
}

// One bit for each kind of number
int32_t classify(uint32_t a) {
	bool negative = a & SIGN;
	if (isNan(a)) return isSignalingNan(a) ? 1 << 8 : 1 << 9;
	if (isInfinite(a)) return negative ? 1 << 0 : 1 << 7;
	if (isZero(a)) return negative ? 1 << 3 : 1 << 4;
	if ((a & INFINITE) == 0) return negative ? 1 << 2 : 1 << 5; // subnormal
	return negative ? 1 << 1 : 1 << 6;
}

} // namespace

FloatResult calculateFloat(const Instruction &inst, int32_t first, int32_t second, int32_t third) {
	const uint32_t ONE = 0x3f800000;
	uint32_t a = (uint32_t)first, b = (uint32_t)second, c = (uint32_t)third;
	int rounding = inst.rounding;
	switch (inst.op) {
		case OpCode::FMADD_S: return multiplyAdd(a, b, c, rounding);
		case OpCode::FMSUB_S: return multiplyAdd(a, b, c ^ SIGN, rounding);
		case OpCode::FNMSUB_S: return multiplyAdd(a ^ SIGN, b, c, rounding);
		case OpCode::FNMADD_S: return multiplyAdd(a ^ SIGN, b, c ^ SIGN, rounding);
		case OpCode::FADD_S: return multiplyAdd(a, ONE, b, rounding);
		case OpCode::FSUB_S: return multiplyAdd(a, ONE, b ^ SIGN, rounding);
		case OpCode::FMUL_S: return multiplyAdd(a, b, (a ^ b) & SIGN, rounding); // keeps the sign of a zero
		case OpCode::FDIV_S: return divide(a, b, rounding);
		case OpCode::FSQRT_S: return squareRoot(a, rounding);
		case OpCode::FSGNJ_S: return {(int32_t)((a & ~SIGN) | (b & SIGN))};
		case OpCode::FSGNJN_S: return {(int32_t)((a & ~SIGN) | (~b & SIGN))};
		case OpCode::FSGNJX_S: return {(int32_t)(a ^ (b & SIGN))};
		case OpCode::FMIN_S: return smallerOrLarger(false, a, b);
		case OpCode::FMAX_S: return smallerOrLarger(true, a, b);
		case OpCode::FEQ_S:
		case OpCode::FLT_S:
		case OpCode::FLE_S: return compare(inst.op, a, b);
		case OpCode::FCLASS_S: return {classify(a)};
		case OpCode::FCVT_W_S: return toInteger(a, true, rounding);
		case OpCode::FCVT_WU_S: return toInteger(a, false, rounding);
		case OpCode::FCVT_S_W: return fromInteger(a, true, rounding);
		case OpCode::FCVT_S_WU: return fromInteger(a, false, rounding);
		case OpCode::FMV_X_W:
		case OpCode::FMV_W_X: return {first};
		default: return {0};
	}
}

float asFloat(int32_t bits) {
	float value;
	std::memcpy(&value, &bits, sizeof value);
	return value;
}
