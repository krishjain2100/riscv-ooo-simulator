// The parts of CoreMark that depend on the processor: the clock and printing
#include <stdarg.h>
#include "coremark.h"
#include "../lib/io.h"

// The simulator has no clock speed. At 1 MHz, a second is a million cycles, and the iterations per
// second are the CoreMark/MHz.
#define TICKS_PER_SECOND 1000000

volatile ee_s32 seed1_volatile = 0, seed2_volatile = 0, seed3_volatile = 0x66; // a performance run
volatile ee_s32 seed4_volatile = ITERATIONS;
volatile ee_s32 seed5_volatile = 0; // every algorithm
ee_u32 default_num_contexts = 1;

static CORE_TICKS started, stopped;

static CORE_TICKS cycles(void) {
	CORE_TICKS now;
	__asm__ volatile("rdcycle %0" : "=r"(now));
	return now;
}

void start_time(void) { started = cycles(); }
void stop_time(void) { stopped = cycles(); }
CORE_TICKS get_time(void) { return stopped - started; }
secs_ret time_in_secs(CORE_TICKS ticks) { return ticks / TICKS_PER_SECOND; }

void portable_init(core_portable *p, int *argc, char *argv[]) {
	(void)argc;
	(void)argv;
	p->portable_id = 1;
}

// CoreMark only prints whole numbers without floating point, so this adds the exact score
void portable_fini(core_portable *p) {
	ee_u32 thousandths = 1000000000 / (get_time() / ITERATIONS);
	ee_printf("CoreMark/MHz     : %d.%d%d%d\n", thousandths / 1000, thousandths / 100 % 10,
		thousandths / 10 % 10, thousandths % 10);
	p->portable_id = 0;
}

static char line[256];
static int length = 0;

static void put(char c) {
	line[length++] = c;
	if (c != '\n' && length < (int)sizeof line - 1) return;
	line[length] = 0;
	print(line);
	length = 0;
}

static void put_number(ee_u32 value, ee_u32 base, int digits) {
	if (digits > 1 || value >= base) put_number(value / base, base, digits - 1);
	put("0123456789abcdef"[value % base]);
}

// Only what CoreMark uses: %s, %d, %u, and %x with 4 digits
int ee_printf(const char *format, ...) {
	va_list values;
	va_start(values, format);
	for (; *format; format++) {
		if (*format != '%') {
			put(*format);
			continue;
		}
		do format++; while ((*format >= '0' && *format <= '9') || *format == 'l');
		if (*format == 's') {
			for (const char *s = va_arg(values, const char *); *s; s++) put(*s);
			continue;
		}
		ee_u32 value = va_arg(values, ee_u32);
		if (*format == 'd' && (ee_s32)value < 0) {
			put('-');
			value = 0u - value;
		}
		put_number(value, *format == 'x' ? 16 : 10, *format == 'x' ? 4 : 1);
	}
	va_end(values);
	return 0;
}
