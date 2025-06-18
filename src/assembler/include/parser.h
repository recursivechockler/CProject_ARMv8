#ifndef PARSER_H
#define PARSER_H

#include <stdint.h>
#include <stdbool.h>

#define MNEMONIC_TABLE_SIZE 128
#define MAX_OPS            4

// Opcodes
typedef enum {
    OP_ADD, OP_ADDS, OP_SUB, OP_SUBS,
    OP_AND, OP_ANDS, OP_ORR, OP_EOR,
    OP_BIC, OP_BICS, OP_ORN, OP_EON,
    OP_CMP, OP_CMN, OP_NEG, OP_NEGS,
    OP_MVN, OP_MOV, OP_MOVZ, OP_MOVN, OP_MOVK,
    OP_MUL, OP_MADD, OP_MSUB, OP_MNEG,
    OP_B, OP_BR, OP_LDR, OP_STR,
    OP_INT, OP_B_COND
} Opcode;

// Condition codes
typedef enum { COND_EQ = 0, COND_NE = 1, COND_GE = 10, COND_LT = 11, COND_GT = 12, COND_LE = 13, COND_AL = 14} CondCode;

// Addressing modes for memory operands
typedef enum { AM_UNSIGNED, AM_PRE_INDEX, AM_POST_INDEX, AM_REG_OFFSET, AM_LITERAL } AddrMode;

// Operand types
typedef enum { OP_TYPE_REG, OP_TYPE_IMM, OP_TYPE_LABEL, OP_TYPE_MEM } OpType;
typedef enum { SHIFT_NONE, LSL, LSR, ASR, ROR } ShiftType;

typedef struct {
    bool     is_64;
    uint8_t  reg_no;
} Reg;

typedef struct {
    OpType    type;
    ShiftType shift;
    int       shift_amt;
    union {
        Reg      reg;
        int64_t  imm;
        char    *label;
        struct {
            AddrMode mode;
            uint8_t  base_reg;
            uint8_t  index_reg;
            int64_t  offset;
            char    *label; // for literal
        } mem;
    };
} Operand;

typedef struct {
    uint32_t   address;
    Opcode     opcode;
    CondCode   cond;
    uint8_t    num_ops;
    Operand    ops[MAX_OPS];
} IRInstr;

// Parser API
void   init_mnemonic_table(void);
IRInstr *parse_ir(char **tokens, int count, uint32_t address);
void     free_ir(IRInstr *instr);
bool     mnemonic_to_opcode(const char *m, Opcode *out_op, CondCode *out_cond, int *out_arity);

#endif // PARSER_H