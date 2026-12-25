# A load that needs more than an earlier store wrote waits until the store reaches the cache
# options: --perfect-caches
addi x1, x0, 7
sb x1, 13(x0)
lw x2, 12(x0)
add x4, x2, x0
