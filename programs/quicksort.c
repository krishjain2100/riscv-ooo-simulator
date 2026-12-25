// Sorts 1,000 pseudo-random numbers. Its branches are hard to predict.
#include "lib/io.h"

#define COUNT 1000

static int numbers[COUNT];

static void sort(int *a, int low, int high) {
	if (low >= high) return;
	int pivot = a[(low + high) / 2], i = low, j = high;
	while (i <= j) {
		while (a[i] < pivot) i++;
		while (a[j] > pivot) j--;
		if (i <= j) {
			int t = a[i];
			a[i++] = a[j];
			a[j--] = t;
		}
	}
	sort(a, low, j);
	sort(a, i, high);
}

int main(void) {
	unsigned seed = 1;
	for (int i = 0; i < COUNT; i++) {
		seed = seed * 1103515245u + 12345u;
		numbers[i] = (int)(seed >> 16) % 10000 - 5000;
	}
	sort(numbers, 0, COUNT - 1);
	for (int i = 1; i < COUNT; i++) {
		if (numbers[i - 1] > numbers[i]) {
			print("not sorted\n");
			return 1;
		}
	}
	print("sorted, from ");
	print_int(numbers[0]);
	print(" to ");
	print_int(numbers[COUNT - 1]);
	print("\n");
	return 0;
}
