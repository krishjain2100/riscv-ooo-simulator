# A changed line is written back before it is replaced
# options: --dcache-size 16 --line-size 16 --ways 1 --mem-lat 3
addi x1, x0, 7
sw x1, 0(x0)
lw x2, 16(x0)
lw x3, 0(x0)
