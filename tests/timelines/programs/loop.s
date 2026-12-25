# A loop trains the branch target buffer
# options: --perfect-caches
addi x1, x0, 3
loop: addi x1, x1, -1
bne x1, x0, loop
add x2, x0, x0
