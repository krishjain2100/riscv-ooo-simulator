// Multiplies two 32x32 matrices. Its data takes 12 KiB.
#include "lib/io.h"

#define N 32

static int a[N][N], b[N][N], c[N][N];

int main(void) {
	for (int i = 0; i < N; i++) {
		for (int j = 0; j < N; j++) {
			a[i][j] = i + j;
			b[i][j] = i * j - 100;
		}
	}
	for (int i = 0; i < N; i++) {
		for (int j = 0; j < N; j++) {
			int sum = 0;
			for (int k = 0; k < N; k++) sum += a[i][k] * b[k][j];
			c[i][j] = sum;
		}
	}
	unsigned sum = 0;
	for (int i = 0; i < N; i++) {
		for (int j = 0; j < N; j++) sum = sum * 31 + (unsigned)c[i][j];
	}
	print("matrix checksum ");
	print_int((int)sum);
	print("\n");
	return 0;
}
