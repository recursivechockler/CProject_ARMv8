#ifndef DECODE_H
#define DECODE_H

#include <stdint.h>
#include "state.h"

typedef enum {
    DP_IMM,
    DP_REG,
    LOAD_LITERAL,
    SINGLE_DATA_TRANSFER,
    BRANCH
} OpClass;

typedef enum {
/* Arithmetic */
ADD, ADDS, SUB, SUBS,
/* Logical */
AND, ANDS, ORR, ORN, EOR, EON, BIC, BICS,
/* Multiply */
MADD, MSUB,
} OpCode;

typedef enum {
    LSL,
    LSR,
    ASR,
    ROR
} ShiftType;

typedef struct {
    OpClass opclass;
    OpCode  opcode;
    uint8_t Rd;
    uint8_t Rn;
    uint8_t Rm;
    uint8_t Ra;
    uint64_t imm;
    uint8_t sf;
    ShiftType shift_type;
    uint8_t shift_amount;
    // uint8_t cond;
} DecodedInstruction;



void read_dp_immediate(uint32_t raw, DecodedInstruction* d);
void read_dp_register(uint32_t raw, DecodedInstruction* d);
void read_single_data_transfer(uint32_t raw, DecodedInstruction* d);
void read_load_literal(uint32_t raw, DecodedInstruction* d);
void read_branch(uint32_t raw, DecodedInstruction* d);

DecodedInstruction decode(uint32_t raw);

#endif