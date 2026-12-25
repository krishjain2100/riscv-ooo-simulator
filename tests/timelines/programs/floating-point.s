# Floating point has its own units, and its divider does one instruction at a time
# options: --perfect-caches --fp-div-lat 4
.data
A: .float 1.5, 2
.text
flw f1, A(x0)
flw f2, 4(x0)
fmadd.s f3, f1, f2, f1
fdiv.s f4, f1, f2
fsqrt.s f5, f2
add x1, x2, x3
flt.s x4, f3, f4
