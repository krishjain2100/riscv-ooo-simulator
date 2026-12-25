#include "io.h"

#ifdef HOST // for checking a program's output against this computer
#include <stdio.h>
static void write_out(const char *text, int count) { fwrite(text, 1, count, stdout); }
#else
#include <stddef.h>

static void write_out(const char *text, int count) {
	register int a0 __asm__("a0") = 1;
	register const char *a1 __asm__("a1") = text;
	register int a2 __asm__("a2") = count;
	register int a7 __asm__("a7") = 64;
	__asm__ volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a2), "r"(a7) : "memory");
}

// The compiler can call these even if the program doesn't
void *memset(void *destination, int value, size_t count) {
	char *d = destination;
	while (count--) *d++ = (char)value;
	return destination;
}

void *memcpy(void *restrict destination, const void *restrict source, size_t count) {
	char *d = destination;
	const char *s = source;
	while (count--) *d++ = *s++;
	return destination;
}
#endif

void print(const char *text) {
	int length = 0;
	while (text[length]) length++;
	write_out(text, length);
}

void print_int(int value) {
	char digits[12];
	int i = sizeof digits;
	unsigned rest = value < 0 ? 0u - (unsigned)value : (unsigned)value;
	do {
		digits[--i] = (char)('0' + rest % 10);
		rest /= 10;
	} while (rest);
	if (value < 0) digits[--i] = '-';
	write_out(digits + i, (int)sizeof digits - i);
}
