# A second branch waits for a checkpoint
# options: --perfect-caches --checkpoints 1
div x1, x0, x0
beq x0, x0, a
a: beq x0, x0, b
b: add x2, x0, x0
