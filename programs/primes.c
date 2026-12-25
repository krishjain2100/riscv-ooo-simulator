// Counts the primes below 20,000 with a sieve. It writes one byte at a time across 20 KB.
#include "lib/io.h"

#define LIMIT 20000

static char composite[LIMIT];

int main(void) {
	int count = 0;
	for (int i = 2; i < LIMIT; i++) {
		if (composite[i]) continue;
		count++;
		for (int j = i + i; j < LIMIT; j += i) composite[j] = 1;
	}
	print_int(count);
	print(" primes below ");
	print_int(LIMIT);
	print("\n");
	return 0;
}
