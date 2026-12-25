# Adds up the four numbers in A and stores the total in S
.data
A:    .word 10, 20, 30, 40
S:    .word 0

.text
      li   x1, 4            # numbers left
loop: lw   x3, A(x2)
      add  x4, x4, x3
      addi x2, x2, 4
      addi x1, x1, -1
      bnez x1, loop
      sw   x4, S(x0)
