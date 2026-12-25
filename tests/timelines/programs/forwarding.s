# A load takes its value from an earlier store
# options: --perfect-caches
addi x1, x0, 7
sw x1, 12(x0)
lw x2, 12(x0)
lbu x3, 13(x0)
add x4, x2, x3
