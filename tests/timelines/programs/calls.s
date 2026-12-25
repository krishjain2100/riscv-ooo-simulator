# Return addresses come from the return stack
# options: --perfect-caches
call f
call f
j end
f: addi x2, x2, 1
ret
end: ebreak
