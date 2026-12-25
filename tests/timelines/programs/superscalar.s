# Two instructions per cycle, unless one needs the other or a branch is taken
# options: --perfect-caches --width 2 --cdb-width 2 --adders 2
add x1, x2, x3
add x4, x5, x6
add x7, x1, x4
add x8, x7, x7
j over
add x9, x9, x9
over: add x10, x8, x8
add x11, x2, x2
