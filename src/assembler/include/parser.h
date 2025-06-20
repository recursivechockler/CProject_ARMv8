// parser.h
// ─────────────────
// Public interface and core data structure definitions for the parser module.
// This file is central to the assembler, as it defines the Intermediate Representation (IR)
// that is used to pass structured instruction data between the parser and the encoder.

#ifndef PARSER_H
#define PARSER_H

#include <stdint.h>  // For fixed-width integer types like uint32_t, int64_t.
#include <stdbool.h> // For the bool type.

// Defines the size of the hash table used for mnemonic lookups.
#define MNEMONIC_TABLE_SIZE 128
// Defines the maximum number of operands an instruction can have.
#define MAX_OPS            4

/**
 * @brief Defines all possible instruction operations recognized by the assembler.
 * These are the internal representations of the assembly mnemonics.
 */
typedef enum {
    // Data Processing (Arithmetic & Logical)
    OP_ADD, OP_ADDS, OP_SUB, OP_SUBS,
    OP_AND, OP_ANDS, OP_ORR, OP_EOR,
    OP_BIC, OP_BICS, OP_ORN, OP_EON,
    // Aliases & Compare/Test
    OP_CMP, OP_CMN, OP_NEG, OP_NEGS,
    OP_MVN, OP_MOV,
    // Wide Move
    OP_MOVZ, OP_MOVN, OP_MOVK,
    // Multiply
    OP_MUL, OP_MADD, OP_MSUB, OP_MNEG,
    // Branch & Data Transfer
    OP_B, OP_BR, OP_LDR, OP_STR,
    // Special & Pseudo-ops
    OP_INT, OP_B_COND // .int pseudo-op and conditional branch
} Opcode;

/**
 * @brief Defines the condition codes for conditional branch instructions (e.g., b.eq).
 * The values correspond to the 4-bit encoding in the ARM64 instruction format.
 */
typedef enum { COND_EQ = 0, COND_NE = 1, COND_GE = 10, COND_LT = 11, COND_GT = 12, COND_LE = 13, COND_AL = 14} CondCode;

/**
 * @brief Defines the various addressing modes for memory access instructions (LDR/STR).
 */
typedef enum { AM_UNSIGNED, AM_PRE_INDEX, AM_POST_INDEX, AM_REG_OFFSET, AM_LITERAL } AddrMode;

/**
 * @brief Defines the different types of operands an instruction can have.
 */
typedef enum { OP_TYPE_REG, OP_TYPE_IMM, OP_TYPE_LABEL, OP_TYPE_MEM } OpType;

/**
 * @brief Defines the types of shifts that can be applied to an operand.
 */
typedef enum { SHIFT_NONE, LSL, LSR, ASR, ROR } ShiftType;

/**
 * @brief Represents a single ARM64 register operand.
 */
typedef struct {
    bool     is_64;    // True if it's a 64-bit register (x0-x30), false for 32-bit (w0-w30).
    uint8_t  reg_no;   // The register number (0-31).
} Reg;

/**
 * @brief Represents a single, generic operand for an instruction.
 * This is a tagged union, where 'type' determines which field of the union is active.
 */
typedef struct {
    OpType    type;      // The type of this operand (register, immediate, etc.).
    ShiftType shift;     // The type of shift applied to this operand (if any).
    int       shift_amt; // The amount of shift applied.
    union {
        Reg      reg;   // Active if type is OP_TYPE_REG.
        int64_t  imm;   // Active if type is OP_TYPE_IMM.
        char    *label; // Active if type is OP_TYPE_LABEL.
        struct {        // Active if type is OP_TYPE_MEM.
            AddrMode mode;      // The specific addressing mode used.
            uint8_t  base_reg;  // The base register (e.g., Xn).
            uint8_t  index_reg; // The index register (for register offset mode).
            int64_t  offset;    // The immediate offset.
            char    *label;     // Used for PC-relative literal loads (=label).
        } mem;
    };
} Operand;

/**
 * @brief The main Intermediate Representation (IR) for a single instruction.
 * This structure holds all the parsed information needed by the encoder to generate machine code.
 */
typedef struct {
    uint32_t   address;   // The memory address of this instruction.
    Opcode     opcode;    // The operation to be performed.
    CondCode   cond;      // The condition code (only relevant for OP_B_COND).
    uint8_t    num_ops;   // The number of operands this instruction uses.
    Operand    ops[MAX_OPS]; // An array holding the parsed operands.
} IRInstr;

// --- Parser Public API ---

/**
 * @brief Initializes the internal mnemonic-to-opcode hash table. Must be called once before parsing.
 */
void   init_mnemonic_table(void);

/**
 * @brief Parses an array of string tokens into a structured IRInstr.
 * @param tokens The array of token strings for a single line of code.
 * @param count The number of tokens.
 * @param address The memory address of the instruction.
 * @return A pointer to a newly allocated IRInstr, or NULL on parsing failure.
 */
IRInstr *parse_ir(char **tokens, int count, uint32_t address);

/**
 * @brief Frees all memory associated with an IRInstr, including any allocated labels.
 * @param instr The instruction to free.
 */
void     free_ir(IRInstr *instr);

/**
 * @brief Converts a mnemonic string into its corresponding Opcode and arity.
 * This is the main lookup function, handling special cases like conditional branches.
 * @param m The mnemonic string (e.g., "add", "b.eq").
 * @param out_op Pointer to store the resulting Opcode.
 * @param out_cond Pointer to store the resulting CondCode.
 * @param out_arity Pointer to store the instruction's arity.
 * @return True if the mnemonic is valid, false otherwise.
 */
bool     mnemonic_to_opcode(const char *m, Opcode *out_op, CondCode *out_cond, int *out_arity);

#endif // PARSER_H