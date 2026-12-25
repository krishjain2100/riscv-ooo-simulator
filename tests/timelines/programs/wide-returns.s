# A misprediction undoes what a return fetched with the branch did to the return stack
# options: --perfect-caches --width 2 --timeline 24-40
li x6, 3
again: call f
addi x6, x6, -1
bgez x6, again
ebreak
f: beqz x6, other
ret
other: nop
ret
