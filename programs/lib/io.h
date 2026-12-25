#pragma once

void print(const char *text);
void print_int(int value);

// With six decimals. Here, so that programs without floating point don't contain it.
static inline void print_float(float value) {
	if (value < 0) {
		print("-");
		value = -value;
	}
	int whole = (int)value;
	int millionths = (int)((value - (float)whole) * 1000000);
	print_int(whole);
	print(".");
	for (int digit = 100000; digit > 1 && millionths < digit; digit /= 10) print("0");
	print_int(millionths);
}
