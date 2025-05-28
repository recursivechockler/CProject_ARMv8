    .arch armv8-a
    .text
    .global _start
_start:
    // — three DP-REG arithmetic:
    add   x0, x1, x2           // ADD, no shift
    adds  w3, w4, w5, lsl #3   // ADDS, 32-bit w, shift = 3
    sub   x6, x7, x8, lsr #1   // SUB, shift = 1

    // — one DP-REG logical:
    orr   x9, x9, x10, asr #2  // ORR, 64-bit

    // — one multiply-add:
    madd  x11, x12, x13, x14   // MADD

    // — one “other” (branch) to test non-DP-REG
    b     _start               // unconditional branch

    // fill to make at least 8 instructions
    .word    0xFFFF0000           // some data word
