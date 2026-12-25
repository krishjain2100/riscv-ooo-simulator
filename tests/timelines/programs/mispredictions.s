# Taken branches are followed at decode, wrong ones are undone, and an exception ends the program
# options: --perfect-caches
beq x0, x1, done
add x2, x0, x0
done: beq x0, x0, end
addi x3, x0, 1
end: bne x0, x0, done
lw x4, 2(x0)
add x5, x0, x0
