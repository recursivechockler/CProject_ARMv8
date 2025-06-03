#ifndef DECODE_H
#define DECODE_H

#include <stdint.h>

typedef enum {
    DP_IMM,
    DP_REG,
    LOAD_STORE,
    BRANCH,
    HALT,
    UNKNOWN
} Group;

// Immediate-arithmetic opcodes
typedef enum {
    OP_ADD,
    OP_ADDS,
    OP_SUB,
    OP_SUBS,
    OP_MOVN,
    OP_MOVZ,
    OP_MOVK
} ImmOpcode;

// Register-based opcodes
typedef enum {
    ROP_ADD,
    ROP_ADDS,
    ROP_SUB,
    ROP_SUBS,
    ROP_AND,
    ROP_ANDS,
    ROP_ORR,
    ROP_ORN,
    ROP_EOR,
    ROP_EON,
    ROP_BIC,
    ROP_BICS,
    ROP_MADD,
    ROP_MSUB
} RegOpcode;

// Shift types for DP-REG
typedef enum {
    SHIFT_LSL = 0,
    SHIFT_LSR = 1,
    SHIFT_ASR = 2,
    SHIFT_ROR = 3
} ShiftType;

// adressing modes for Read_Load_Store
typedef enum {
    UNSIGNED_OFFSET = 0,
    PRE_INDEXED = 1,
    POST_INDEXED = 2,
    REGISTER_OFFSET = 3,
    LITERAL = 4
} AdressingMode;

typedef enum {
    EQ = 0b0000,
    NE = 0b0001,
    GE = 0b1010,
    LT = 0b1011,
    GT = 0b1100,
    LE = 0b1101,
    AL = 0b1110
} Condition;

typedef enum {
    OFFSET,
    DIRECT
} BranchType;


typedef struct {
    uint32_t raw;
    Group group; // Instruction group
    uint8_t sf; // 0=W, 1=X

    // DP-IMM fields
    ImmOpcode immopc; // which immediate op
    uint8_t Rd, Rn; // regs
    uint64_t imm; // immediate value (possibly shifted)
    uint8_t shift; // 0=none, 1=LSL #12
    int32_t hw;

    // DP-REG fields
    RegOpcode regopc;
    uint8_t Rd_r, Rn_r, Rm;
    uint8_t Ra;
    ShiftType shift_type;
    uint8_t shift_amount;

    // Read_Load_Store fields
    uint8_t Rt; // target register (data could be stored here or loaded)
    AdressingMode adressing_mode; // stores the addressing mode

    // Load_Literal
    int32_t simm19; // signed 19 bit value 

    // Single_Data_Transfer
    uint8_t L; // stores whether it is load from memory to register or store from register to memory
    uint8_t SDT_xn;
    uint8_t xm; // Register for Offset
    int16_t simm9; // Pre/Post index signed 9 bit integer
    uint16_t imm12; // Unsigned Offset 

    //Branch fields
    BranchType branchType;
    Condition condition;
    int64_t offset;
    uint8_t XnB;

    //MADD MSUB

} DecodedInstruction;

void setGroup(uint32_t raw, DecodedInstruction* d);

void read_dp_imm(uint32_t raw, DecodedInstruction* d);
void read_dp_reg(uint32_t raw, DecodedInstruction* d);
void read_load_store(uint32_t raw, DecodedInstruction* d);
void read_branch(uint32_t raw, DecodedInstruction* d);

DecodedInstruction decode(uint32_t raw);

#endif