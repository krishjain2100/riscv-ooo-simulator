# Out-of-Order RISC-V Processor Simulator

A cycle-by-cycle C++17 simulator of an out-of-order processor using Tomasulo's algorithm, for a subset of RISC-V.

- Register renaming, with reservation stations for each execution unit
- Reorder buffer for in-order commit and precise exceptions
- In-order load/store queue with store-to-load forwarding
- 2-bit branch prediction with full flush on a misprediction

## Run

```bash
make compile
cp tests/code3.txt program.txt
./main program.txt
```

The simulator rewrites the program file while preprocessing it, so run it on a copy.

## Tests

Matches expected memory after every cycle on the 7 programs in [`tests/`](tests/). Branch prediction was 81% accurate across them (1,264 of 1,551).

The expected results are gzipped. They list memory after every cycle, then the final state. `./main` prints only the final state.

## Credits

Coursework for COL216, IIT Delhi. The course provided the specification, class skeleton and sample programs; I implemented the processor.
