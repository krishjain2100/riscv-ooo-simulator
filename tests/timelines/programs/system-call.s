# A system call waits for earlier stores to reach the cache
# options: --perfect-caches --hit-lat 4
sw x0, 0(x0)
li a7, 93
ecall
addi x5, x0, 1
