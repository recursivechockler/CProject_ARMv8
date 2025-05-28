#ifndef DECODE_H
#define DECODE_H

#include <stdint.h>
#include "state.h"

typedef enum {
    DP_IMM,
    DP_REG,
    LOAD,
    STORE,
    BRANCH_UNCOND,
    BRANCH_REG,
    BRANCH_COND,
    HALT
} OpClass;

typedef enum {
    ADD,
    ADDS,
    SUB,
    SUBS
} OpCode;

typedef struct {
    OpClass opclass;
    OpCode  opcode;
    uint8_t Rd;
    uint8_t Rn;
    uint8_t Rm;
    // uint8_t Ra;
    uint64_t imm;
    uint8_t sf;
    // uint8_t shift_type;
    // uint8_t shift_amount;
    // uint8_t cond;
} DecodedInstruction;

DecodedInstruction decode(uint32_t raw);

#endif