OUTPUT_ARCH(riscv)
ENTRY(_start)

SECTIONS {
	. = 0x1000;
	.text   : { *(.text.init) *(.text .text.*) }
	.rodata : { *(.rodata .rodata.* .srodata .srodata.*) }
	.data   : { *(.data .data.* .sdata .sdata.*) }
	.bss    : { *(.bss .bss.* .sbss .sbss.* COMMON) }
	/DISCARD/ : { *(.comment) *(.riscv.attributes) *(.note*) }
}

stack_top = 0x100000; /* the end of memory: 1 MiB */
