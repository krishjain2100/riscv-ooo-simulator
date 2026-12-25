# The divider does one instruction at a time
# options: --perfect-caches
addi x1, x0, 6
addi x2, x0, 2
div x3, x1, x2
rem x4, x1, x1
add x5, x3, x4
