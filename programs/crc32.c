// Checksum of 4 KiB, one bit at a time. Mostly shifts and exclusive-ors, one after another.
#include "lib/io.h"

#define SIZE 4096

static unsigned char data[SIZE];

int main(void) {
	for (int i = 0; i < SIZE; i++) data[i] = (unsigned char)(i * 7 + (i >> 8));
	unsigned crc = 0xffffffffu;
	for (int i = 0; i < SIZE; i++) {
		crc ^= data[i];
		for (int bit = 0; bit < 8; bit++) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
	}
	print("crc ");
	print_int((int)~crc);
	print("\n");
	return 0;
}
