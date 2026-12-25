# A full store buffer goes ahead of loads
# options: --perfect-caches --hit-lat 4 --store-buffer 1
mul x1, x0, x0
sw x0, 36(x0)
lw x2, 8(x0)
lw x3, 12(x0)
lw x4, 16(x0)
lw x5, 20(x0)
lw x6, 24(x0)
lw x7, 28(x0)
