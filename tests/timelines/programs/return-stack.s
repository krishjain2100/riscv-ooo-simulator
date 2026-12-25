# A misprediction does not lose return addresses
# options: --perfect-caches --branch-lat 4
call f
j end
f: bne x0, x0, wrong
ret
wrong: ret
end: ebreak
