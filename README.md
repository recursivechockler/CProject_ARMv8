(Commits under mac124)

**Emulator contributions.**

- Implemented core instruction execution logic — built the pipeline that decodes, dispatches, and executes ARM64 instructions against the CPU state.
- Integrated arithmetic, logical, and memory operations into the pipeline, ensuring correct updates to registers, flags, and memory.
- Handled instruction sequencing and state transitions, enabling the emulator to simulate realistic ARM64 program flow.

**Assembler contributions.**

- Parsing and encoding the most common instruction class. This module involved:
    - Data Processing Instruction Parsing: implemented the parsing logic for all arithmetic and logical instructions. This work transformed the tokenized input from Pass 1 into the agreed-upon IR structure, correctly handling immediate operands, register operands, and optional shifts.
    - Alias Handling (DP): translated common aliases like cmp, cmn, tst, and mov into their basic instructions (for example, cmp to subs with the zero register) before the encoding stage.
    - Data Processing Instruction Encoding: developed the main encoding functions that convert the IR for these instructions into their final 32-bit binary format. This required careful bit-level manipulation of the sf, opc, opi, and operand fields.

Also collaborated with teammates to debug instruction handling, validate correctness against test programs, and improve performance of the execution stage.
