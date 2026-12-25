# Cache misses take turns using main memory
# options: --mem-lat 5 --line-size 16
.data
A: .word 5 6 7 8
B: .word 9
.text
lw x1, A(x0)
lw x2, A(x0)
lw x3, B(x0)
add x4, x1, x3
sw x4, A(x0)
