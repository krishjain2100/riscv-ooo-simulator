# Reading a counter waits for earlier instructions, and later ones are fetched after it
# options: --perfect-caches
li x1, 6
mul x2, x1, x1
rdcycle x3
addi x4, x3, 1
