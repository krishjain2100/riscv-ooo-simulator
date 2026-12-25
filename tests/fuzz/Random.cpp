#include "fuzz/Random.h"

uint32_t Random::floatBits() {
	uint32_t sign = chance(2) ? 0x80000000 : 0, fraction = bits() & 0x7fffff;
	if (chance(3)) fraction &= ~0u << range(8, 23); // few bits, so that exact and halfway cases are common
	if (chance(6)) fraction = 0x7fffff - range(0, 2);
	switch (range(0, 5)) {
		case 0: return bits();
		case 1:
			return sign
				| pick<uint32_t>(
					{0, 1, 0x007fffff, 0x00800000, 0x3f800000, 0x3f7fffff, 0x7f7fffff, 0x7f800000, 0x7fc00000,
						0x7f800001, 0x4b000001, 0x4f000000, 0x4effffff, 0x4f800000, 0x3f000000, 0x3fc00000});
		case 2: return sign | (uint32_t)range(0, 2) << 23 | fraction;   // around the smallest
		case 3: return sign | (uint32_t)range(60, 70) << 23 | fraction; // whose products are the smallest
		default: return sign | (uint32_t)range(120, 134) << 23 | fraction;
	}
}
