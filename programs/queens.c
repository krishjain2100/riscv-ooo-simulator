// Counts the ways to place 7 queens so that none attack each other. Mostly recursive calls.
#include "lib/io.h"

#define N 7

static int place(int row, unsigned columns, unsigned left, unsigned right) {
	if (row == N) return 1;
	int ways = 0;
	for (int i = 0; i < N; i++) {
		unsigned bit = 1u << i;
		if ((columns | left | right) & bit) continue;
		ways += place(row + 1, columns | bit, (left | bit) << 1, (right | bit) >> 1);
	}
	return ways;
}

int main(void) {
	print_int(place(0, 0, 0, 0));
	print(" ways to place ");
	print_int(N);
	print(" queens\n");
	return 0;
}
