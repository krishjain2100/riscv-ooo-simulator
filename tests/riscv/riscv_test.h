// The smallest environment that the official tests need: they report through the exit system call.
#ifndef RISCV_TEST_H
#define RISCV_TEST_H

#define RVTEST_RV32U
#define RVTEST_RV64U
#define RVTEST_RV32UF
#define RVTEST_RV64UF
#define TESTNUM gp

#define RVTEST_CODE_BEGIN .section .text.init; .globl _start; _start: li TESTNUM, 0;
#define RVTEST_CODE_END ebreak;
#define RVTEST_PASS li a0, 0; li a7, 93; ecall;
#define RVTEST_FAIL mv a0, TESTNUM; li a7, 93; ecall;

#define EXTRA_DATA
#define RVTEST_DATA_BEGIN
#define RVTEST_DATA_END

#endif
