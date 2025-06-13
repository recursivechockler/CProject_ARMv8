
// include/parser.h
// ─────────────────
// Defines the Intermediate Representation (IR) node for one
// instruction or directive, plus routines to build and tear it down.

#ifndef PARSER_H
#define PARSER_H

#include <stdint.h>
#include <stdbool.h>

//──── Opcode kinds (one per supported mnemonic) ─────────────────────────────────
typedef enum {
    OP_ADD,    OP_ADDS, OP_SUB,   OP_SUBS,
    OP_AND,    OP_ANDS, OP_ORR,   OP_EOR,
    OP_BIC,    OP_BICS, OP_ORN,   OP_EON,
    OP_CMP,    OP_CMN,  OP_NEG,   OP_NEGS,
    OP_MVN,    OP_MOV,  OP_MOVZ,  OP_MOVN,
    OP_MOVK,   OP_MUL,  OP_MADD,  OP_MSUB,
    OP_MNEG,   OP_B,    OP_B_COND,OP_BR,
    OP_LDR,    OP_STR,  OP_INT     // .int directive
} Opcode;

typedef struct {
    const char *mnemonic;
    Opcode opcode;

    // number of tokens to expect after "ldr" or "b.ne"
    int arity;
} MnemonicEntry;

void init_mnemonic_table(void);

#define MNEMONIC_TABLE_SIZE 64  // power of 2 to simplify modulo with &

//──── Condition codes for conditional branches (b.cond) ─────────────────────────
typedef enum {
    COND_EQ, COND_NE, COND_GE, COND_LT,
    COND_GT, COND_LE, COND_AL
} CondCode;

//──── Addressing modes for memory operands ──────────────────────────────────────
typedef enum {
    AM_UNSIGNED,    // [Xn{, #imm}]
    AM_PRE_INDEX,   // [Xn, #simm]!
    AM_POST_INDEX,  // [Xn], #simm
    AM_REG_OFFSET,  // [Xn, Xm]
    AM_LITERAL      // literal pool load
} AddrMode;

//──── Shift types for register/immediate operands ────────────────────────────────
typedef enum {
    SHIFT_NONE, LSL, LSR, ASR, ROR
} ShiftType;

//──── Operand type discriminator ─────────────────────────────────────────────────
typedef enum {
    OP_TYPE_REG,    // register operand
    OP_TYPE_IMM,    // immediate literal
    OP_TYPE_LABEL,  // label reference
    OP_TYPE_MEM     // memory operand
} OpType;

//──── One operand in an instruction ─────────────────────────────────────────────
typedef struct {
    OpType     type;       // which union field is valid
    ShiftType  shift;      // shift kind (if any)
    int        shift_amt;  // number of bits to shift

    union {
        // 1) Register operand: x0–x30 or w0–w30, plus SP, ZR, PC
        struct {
            uint8_t reg_no; // 0–30
            bool    is_64;  // true = Xn, false = Wn
        } reg;

        // 2) Immediate literal (#42, #0xFF, etc.)
        int64_t imm;

        // 3) Label reference (forward/backward)
        char *label;

        // 4) Memory operand ([Xn,#imm], [Xn,Xm], etc.)
        struct {
            uint8_t  base_reg;  // Xn or SP
            uint8_t  index_reg; // Xm if reg-offset
            int64_t  offset;    // signed or unsigned immediate
            AddrMode mode;      // addressing mode
            char    *label;     // for literal loads
        } mem;
    };
} Operand;

//──── The IR node for one instruction or directive ──────────────────────────────
typedef struct {
    uint32_t  address;   // address to load this instruction in memory
    Opcode    opcode;    // which operation
    CondCode  cond;      // only if opcode==OP_B_COND
    uint8_t   num_ops;   // count of valid entries in ops[]
    Operand   ops[4];    // up to 4 operands
} IRInstr;

/**
 * Parse a tokenized line into a new IRInstr.
 *
 * @param tokens   Array of tokens (mnemonic + operands).
 * @param count    Number of tokens.
 * @param address  The byte address this instruction will occupy.
 * @return         A malloc’d IRInstr; must be freed with free_ir().
 */
IRInstr *parse_ir(char **tokens, int count, uint32_t address);

/**
 * Free an IRInstr and all its malloc’d contents (e.g. labels).
 *
 * @param instr    IRInstr* returned by parse_ir.
 */
void free_ir(IRInstr *instr);

#endif // PARSER_H
