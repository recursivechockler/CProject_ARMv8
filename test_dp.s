    .arch armv8-a
    .text
    .global _start
_start:
    // DP-IMM arithmetic
    add   x0,  x1, #1
    adds  w2,  w3, #2
    sub   x4,  x5, #3
    subs  w6,  w7, #4

    // DP-IMM wide moves
    movn  x8,  #0xff,  lsl #16
    movz  w9,  #0xaa,  lsl #0
    movk  x10, #0x1234, lsl #16

    // DP-REG arithmetic
    add   x11, x12, x13
    adds  w14, w15, w16
    sub   x17, x18, x19
    subs  w20, w21, w22

    // DP-REG logical
    and   x23, x24, x25
    ands  w26, w27, w28, lsl #3
    orn   x0,  x1,  x2,  lsr #2
    eor   x3,  x4,  x5
    eon   x6,  x7,  x8
    bic   x9,  x10, x11
    bics  w12, w13, w14

    // DP-REG multiply-add/sub
    madd  x15, x16, x17, x18
    msub  w19, w20, w21, w22

    // loop forever
    b     _start
