# A full store buffer holds up commit
# options: --perfect-caches --hit-lat 4 --store-buffer 1
sw x0, 0(x0)
sw x0, 4(x0)
sw x0, 8(x0)
sw x0, 12(x0)
