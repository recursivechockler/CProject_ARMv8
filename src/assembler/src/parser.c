#include "parser.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <inttypes.h>
#include <ctype.h>

// Defines the structure for an entry in the mnemonic lookup table.
typedef struct {
    const char *mnemonic; // The assembly instruction string (e.g., "add", "ldr")
    Opcode      opcode;   // The corresponding internal opcode enum.
    int         arity;    // The number of operands this instruction takes (its arity).
} MnemonicEntry;

// A static hash table to store all recognized mnemonics for fast lookups.
static MnemonicEntry mnemonic_table[MNEMONIC_TABLE_SIZE];

/**
 * @brief  Generates a hash value for a given string using the djb2 algorithm.
 * @param  s The input string (mnemonic).
 * @return The 32-bit hash value.
 */
static uint32_t hash_mnemonic(const char *s) {
    uint32_t hash = 5381;
    int c;
    while ((c = *s++)) hash = ((hash << 5) + hash) + c; // hash * 33 + c
    return hash;
}

/**
 * @brief Initializes the mnemonic hash table.
 * This function should be called once at startup. It populates the static hash table
 * with all the instructions the assembler can recognize.
 */
void init_mnemonic_table(void) {
    // A temporary array holding all instruction definitions.
    struct { const char *m; Opcode op; int ar; } entries[] = {
        {"add", OP_ADD, 3},   {"adds", OP_ADDS, 3},
        {"sub", OP_SUB, 3},   {"subs", OP_SUBS, 3},
        {"and", OP_AND, 3},   {"ands", OP_ANDS, 3},
        {"orr", OP_ORR, 3},   {"eor", OP_EOR, 3},
        {"bic", OP_BIC, 3},   {"bics",OP_BICS,3},
        {"orn", OP_ORN, 3},   {"eon", OP_EON, 3},
        {"cmp", OP_CMP, 2},   {"cmn", OP_CMN, 2},
        {"neg", OP_NEG, 2},   {"negs",OP_NEGS,2},
        {"tst", OP_ANDS,2},   // `tst` is an alias for `ands` with a specific encoding
        {"mvn", OP_MVN, 2},
        {"mov", OP_MOV, 2},   {"movz",OP_MOVZ,2},
        {"movn",OP_MOVN,2},   {"movk",OP_MOVK,2},
        {"mul", OP_MUL, 3},   {"madd",OP_MADD,4},
        {"msub",OP_MSUB,4},   {"mneg",OP_MNEG,3},
        {"b",   OP_B,   1},   {"br",  OP_BR,  1},
        {"ldr", OP_LDR, 2},   {"str", OP_STR, 2},
        {".int",OP_INT, 1}    // A pseudo-op treated as a mnemonic
    };
    size_t n = sizeof(entries)/sizeof(entries[0]);

    // Iterate through all defined instructions and insert them into the hash table.
    for (size_t i = 0; i < n; i++) {
        uint32_t h = hash_mnemonic(entries[i].m);
        uint32_t idx = h % MNEMONIC_TABLE_SIZE;
        // Handle hash collisions using linear probing (find the next empty slot).
        while (mnemonic_table[idx].mnemonic) {
            idx = (idx + 1) % MNEMONIC_TABLE_SIZE;
        }
        // Insert the entry into the empty slot.
        mnemonic_table[idx] = (MnemonicEntry){
            .mnemonic = entries[i].m,
            .opcode   = entries[i].op,
            .arity    = entries[i].ar
        };
    }
}

/**
 * @brief  Looks up a mnemonic in the hash table.
 * @param  m The mnemonic string to look up.
 * @param  out_op Pointer to store the resulting Opcode.
 * @param  out_arity Pointer to store the resulting arity.
 * @return True if the mnemonic was found, false otherwise.
 */
static bool lookup_mnemonic(const char *m, Opcode *out_op, int *out_arity) {
    printf("%s\n",m);
    uint32_t h = hash_mnemonic(m);
    uint32_t idx = h % MNEMONIC_TABLE_SIZE;
    // Probe the hash table for a match.
    for (int i = 0; i < MNEMONIC_TABLE_SIZE; i++) {
        MnemonicEntry *e = &mnemonic_table[idx];
        // If a slot is occupied and the mnemonic strings match, we found it.
        if (e->mnemonic && strcmp(e->mnemonic, m) == 0) {
            *out_op    = e->opcode;
            printf("%d\n",e->opcode);
            *out_arity = e->arity;
            return true;
        }
        // If the slot is empty, the mnemonic is not in the table.
        if (!e->mnemonic) return false;
        // Move to the next slot to continue probing.
        idx = (idx + 1) % MNEMONIC_TABLE_SIZE;
    }
    return false; // Table is full and no match was found.
}

/**
 * @brief  Converts a mnemonic string to its opcode, handling special cases.
 * This is the main lookup function used by the parser.
 * @param  m The mnemonic string.
 * @param  out_op Pointer to store the resulting Opcode.
 * @param  out_cond Pointer to store the condition code (for conditional branches).
 * @param  out_arity Pointer to store the resulting arity.
 * @return True on success, false if the mnemonic is unknown.
 */
bool mnemonic_to_opcode(const char *m, Opcode *out_op, CondCode *out_cond, int *out_arity) {
    // First, handle the special case of conditional branches, e.g., "b.eq".
    if (strncmp(m, "b.", 2) == 0) {
        *out_op    = OP_B_COND;
        *out_arity = 1;
        const char *c = m + 2; // The part after "b." is the condition.
        if      (!strcmp(c,"eq")) *out_cond = COND_EQ;
        else if (!strcmp(c,"ne")) *out_cond = COND_NE;
        else if (!strcmp(c,"ge")) *out_cond = COND_GE;
        else if (!strcmp(c,"lt")) *out_cond = COND_LT;
        else if (!strcmp(c,"gt")) *out_cond = COND_GT;
        else if (!strcmp(c,"le")) *out_cond = COND_LE;
        else if (!strcmp(c,"al")) *out_cond = COND_AL; // "always" is a valid, though redundant, condition
        else return false; // Unknown condition.
        return true;
    }
    // For all other instructions, use the standard hash table lookup.
    return lookup_mnemonic(m, out_op, out_arity);
}

// Forward declarations for the recursive-descent style operand parsers.
static Operand parse_register(const char *tok);
static Operand parse_immediate(const char *tok);
static Operand parse_label(const char *tok);
static Operand parse_mem_operand(const char *tok);
static Operand parse_operand(const char *tok);

/**
 * @brief Parses a tokenized line of assembly into a structured IRInstr.
 * @param tokens An array of strings representing the tokens on a line (e.g., {"add", "x0", "x1", "#5"}).
 * @param count The number of tokens.
 * @param address The memory address of this instruction.
 * @return A pointer to a newly allocated IRInstr, or NULL on failure.
 */
IRInstr *parse_ir(char **tokens, int count, uint32_t address) {
    // Allocate memory for the IR instruction.
    IRInstr *I = calloc(1, sizeof *I);
    I->address = address;

    // 1) Determine the opcode, condition code, and arity from the first token.
    if (!mnemonic_to_opcode(tokens[0], &I->opcode, &I->cond, (int*)&I->num_ops)) {
        fprintf(stderr, "Unknown mnemonic: %s\n", tokens[0]);
        free(I);
        return NULL;
    }
    
    // Special case for `.int` pseudo-op: ensure the operand is treated as an immediate
    // by adding a '#' prefix if it's missing (e.g., handling `.int 0x123` like `.int #0x123`).
    if (I->opcode == OP_INT && count > 1 && tokens[1][0] != '#') {
        char buf[64];
        snprintf(buf, sizeof buf, "#%s", tokens[1]);
        free(tokens[1]); // Free the old token
        tokens[1] = strdup(buf); // Replace with the new, prefixed token
    }

    // 2) Parse the expected number of operands for this instruction.
    for (int i = 0; i < I->num_ops; i++) {
        // The dispatcher `parse_operand` determines the type of each operand.
        I->ops[i] = parse_operand(tokens[i + 1]);
    }

    // 3) Handle an optional shift suffix on the last operand.
    //    e.g. `add x0, x1, x2, lsl #4`
    {
        int base_ops = I->num_ops;
        // A shift requires at least the shift name (e.g. "lsl") and a shift amount (e.g. "#4").
        if (count >= base_ops + 3) {
            const char *sh      = tokens[base_ops + 1]; // e.g., "lsl"
            const char *amt_tok = tokens[base_ops + 2]; // e.g., "#4"
            int amt = 0;
            if (amt_tok[0] == '#') {
                const char *num = amt_tok + 1;
                // Handle both hex and decimal shift amounts.
                if (num[0]=='0' && (num[1]=='x'||num[1]=='X')) {
                    amt = (int)strtol(num, NULL, 16);
                } else {
                    amt = atoi(num);
                }
            }
            // Update the last operand with the shift information.
            if      (strcmp(sh,"lsl")==0) I->ops[base_ops-1].shift = LSL;
            else if (strcmp(sh,"lsr")==0) I->ops[base_ops-1].shift = LSR;
            else if (strcmp(sh,"asr")==0) I->ops[base_ops-1].shift = ASR;
            else if (strcmp(sh,"ror")==0) I->ops[base_ops-1].shift = ROR;
            I->ops[base_ops-1].shift_amt = amt;
        }
    }

    return I;
}

/**
 * @brief Frees the memory associated with an IRInstr, including any heap-allocated labels.
 * @param instr The instruction to free.
 */
void free_ir(IRInstr *instr) {
    if (!instr) return;
    for (int i = 0; i < instr->num_ops; i++) {
        Operand *op = &instr->ops[i];
        // Free the label string if it was allocated.
        if (op->type == OP_TYPE_LABEL) free(op->label);
        // Free the label for PC-relative memory operands (`ldr r, =label`).
        if (op->type == OP_TYPE_MEM && op->mem.mode == AM_LITERAL) free(op->mem.label);
    }
    free(instr);
}

// === Individual Operand Parsers ===

/**
 * @brief Parses a token as a register (e.g., "x0", "w1", "sp", "wzr").
 */
static Operand parse_register(const char *tok) {
    Operand op = { .type = OP_TYPE_REG, .shift = SHIFT_NONE, .shift_amt = 0 };
    if (tok[0]=='x' || tok[0]=='w') {
        op.reg.is_64 = (tok[0]=='x'); // 'x' registers are 64-bit.
        // Handle the zero register alias "zr".
        if (!strcmp(tok+1,"zr")) op.reg.reg_no = 31;
        else op.reg.reg_no = atoi(tok+1);
    } else if (!strcmp(tok,"sp")) { // Stack pointer is an alias for register 31 in many contexts.
        op.reg.is_64 = true;  op.reg.reg_no = 31;
    } else if (!strcmp(tok,"wsp")) {
        op.reg.is_64 = false; op.reg.reg_no = 31;
    }
    return op;
}

/**
 * @brief Parses a token as an immediate value (e.g., "#123", "#0xFF").
 */
static Operand parse_immediate(const char *tok) {
    Operand op = { .type = OP_TYPE_IMM, .shift = SHIFT_NONE, .shift_amt = 0 };
    // Immediate values must start with '#'.
    if (tok[0]=='#') {
        if (strstr(tok,"0x")) sscanf(tok+1, "%lx", (unsigned long*)&op.imm); // hex
        else                  sscanf(tok+1, "%ld", &op.imm);                  // decimal
    }
    return op;
}

/**
 * @brief Parses a token as a label, allocating memory to store its name.
 */
static Operand parse_label(const char *tok) {
    Operand op = { .type = OP_TYPE_LABEL, .shift = SHIFT_NONE, .shift_amt = 0 };
    op.label = strdup(tok); // Copy the label name for later lookup in the symbol table.
    return op;
}

/**
 * @brief Parses a memory operand, which can have several complex forms.
 */
static Operand parse_mem_operand(const char *tok) {
    printf("parse_mem_operand: tok = '%s'\n", tok);
    Operand op = { .type = OP_TYPE_MEM, .shift = SHIFT_NONE, .shift_amt = 0 };

    if (tok[0] == '=') {
        op.mem.mode  = AM_LITERAL;
        op.mem.label = strdup(tok + 1);
        return op;
    }

    if (tok[0] == '[') {
        int offset = 0;
        char base[16] = {0}, index[16] = {0};

        // First, explicitly check for post-indexed form
        if (strchr(tok, ']') && strchr(tok, ',') && strchr(tok, '#') && strchr(tok, '[') < strchr(tok, ']') && strchr(tok, ']') < strchr(tok, '#')) {
            // Post-indexed: [xN],#imm
            sscanf(tok, "[%15[^]]", base);
            char *hash = strchr(tok, '#');
            if (hash) offset = (int)strtol(hash + 1, NULL, 0);
            op.mem.mode = AM_POST_INDEX;
            printf("→ Detected post-indexed. base='%s', offset=%d\n", base, offset);
        }

        // Pre-indexed: [xN,#imm]!
        else if (strchr(tok, ']') && strchr(tok, '!')) {
            sscanf(tok, "[%15[^,],", base);
            char *hash = strchr(tok, '#');
            if (hash) offset = (int)strtol(hash + 1, NULL, 0);
            op.mem.mode = AM_PRE_INDEX;
            printf("→ Detected pre-indexed. base='%s', offset=%d\n", base, offset);
        }

        // Unsigned offset: [xN,#imm]
        else if (strchr(tok, ',') && strchr(tok, '#')) {
            sscanf(tok, "[%15[^,]", base);
            char *hash = strchr(tok, '#');
            if (hash) offset = (int)strtol(hash + 1, NULL, 0);
            op.mem.mode = AM_UNSIGNED;
            printf("→ Detected unsigned offset. base='%s', offset=%d\n", base, offset);
        }

        // Register offset: [xN,xM]
        else if (strchr(tok, ',') && !strchr(tok, '#')) {
            sscanf(tok, "[%15[^,],%15[^]]]", base, index);
            op.mem.mode = AM_REG_OFFSET;
            printf("→ Detected reg offset. base='%s', index='%s'\n", base, index);
        }

        // Simple base: [xN]
        else {
            sscanf(tok, "[%15[^]]]", base);
            op.mem.mode = AM_UNSIGNED;
            printf("→ Detected simple base. base='%s'\n", base);
        }

        // Register parsing
        Operand r = parse_register(base);
        op.mem.base_reg = r.reg.reg_no;

        if (index[0]) {
            char *index_trimmed = index;
            while (isspace((unsigned char)*index_trimmed)) index_trimmed++;
            Operand idx = parse_register(index_trimmed);
            op.mem.index_reg = idx.reg.reg_no;
        } else {
            op.mem.index_reg = 0; // No index register.
        }

        op.mem.offset = offset;
        printf("→ Final offset set to %" PRId64 "\n", op.mem.offset);
    }



    return op;
}



// dispatch parse
static Operand parse_operand(const char *tok) {
    if (tok[0] == '#')      return parse_immediate(tok);
    if (tok[0] == '=' || tok[0] == '[') return parse_mem_operand(tok);
    if (tok[0]=='x'||tok[0]=='w'||!strcmp(tok,"sp")||!strcmp(tok,"wsp"))
        return parse_register(tok);
    
    // If it's none of the above, it's treated as a label for an address.
    return parse_label(tok);
}
