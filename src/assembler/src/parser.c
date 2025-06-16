

// src/parser.c
// ─────────────────
// Builds an IRInstr from tokens and known address, tearing down when done.

#include "parser.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Map string mnemonic → Opcode+CondCode and operand count
// this is the list used within init mnemonic table
MnemonicEntry mnemonic_table[MNEMONIC_TABLE_SIZE];

static uint32_t hash_mnemonic(const char *s) {
    // djb2 hash function
    uint32_t hash = 5381;
    int c;
    while ((c = *s++))
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    return hash;
}


void init_mnemonic_table(void) {

    // defines a list of structs, mnemonic; opcode; arity (number of tokens left to parse)
    struct {
        const char *mnemonic;
        Opcode opcode;
        int arity;
    } entries[] = {
        {"add", OP_ADD, 3}, {"adds", OP_ADDS, 3},
        {"sub", OP_SUB, 3}, {"subs", OP_SUBS, 3},
        {"and", OP_AND, 3}, {"ands", OP_ANDS, 3},
        {"orr", OP_ORR, 3}, {"eor", OP_EOR, 3},
        {"bic", OP_BIC, 3}, {"bics", OP_BICS, 3},
        {"orn", OP_ORN, 3}, {"eon", OP_EON, 3},
        {"cmp", OP_CMP, 2}, {"cmn", OP_CMN, 2},
        {"neg", OP_NEG, 2}, {"negs", OP_NEGS, 2},
        {"tst", OP_ANDS, 2}, {"mvn", OP_MVN, 2},
        {"mov", OP_MOV, 2}, {"movz", OP_MOVZ, 2},
        {"movn", OP_MOVN, 2}, {"movk", OP_MOVK, 2},
        {"mul", OP_MUL, 3}, {"madd", OP_MADD, 4},
        {"msub", OP_MSUB, 4}, {"mneg", OP_MNEG, 3},
        {"b", OP_B, 1}, {"br", OP_BR, 1},
        {"ldr", OP_LDR, 2}, {"str", OP_STR, 2},
        {".int", OP_INT, 1},
    };


    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        uint32_t hash = hash_mnemonic(entries[i].mnemonic); // computes a hash based on the mnemonic e.g "add"
        uint32_t idx = hash % MNEMONIC_TABLE_SIZE; // modulos the hash so it lies with the mnemonic list
        // linear probing if this spot in the list is taken, we take the next available place (this stops collisions)
        while (mnemonic_table[idx].mnemonic != NULL) {
            idx = (idx + 1) % MNEMONIC_TABLE_SIZE; 
        }
        // setting the value at this index for easy access
        mnemonic_table[idx] = (MnemonicEntry){
            .mnemonic = entries[i].mnemonic,
            .opcode = entries[i].opcode,
            .arity = entries[i].arity
        };
    }
}

// For regular mnemonics
static bool lookup_mnemonic(const char *m, Opcode *out_op, int *out_arity) {
    uint32_t hash = hash_mnemonic(m);
    uint32_t idx = hash % MNEMONIC_TABLE_SIZE;

    // searches the list until we find the mnemonic by reverse engineering the linear probing
    for (int i = 0; i < MNEMONIC_TABLE_SIZE; i++) {
        const MnemonicEntry *entry = &mnemonic_table[idx];
        if (entry->mnemonic && strcmp(entry->mnemonic, m) == 0) {
            *out_op = entry->opcode;
            *out_arity = entry->arity;
            return true;
        }
        idx = (idx + 1) % MNEMONIC_TABLE_SIZE;
    }
    return false;
}

bool mnemonic_to_opcode(const char *m, Opcode *out_op, CondCode *out_cond, int *out_arity) {
    // Handle conditional branches
    if (strncmp(m, "b.", 2) == 0) {
        *out_op = OP_B_COND;
        *out_arity = 1;

        const char *cond = m + 2;
        if      (strcmp(cond, "eq") == 0) *out_cond = COND_EQ;
        else if (strcmp(cond, "ne") == 0) *out_cond = COND_NE;
        else if (strcmp(cond, "ge") == 0) *out_cond = COND_GE;
        else if (strcmp(cond, "lt") == 0) *out_cond = COND_LT;
        else if (strcmp(cond, "gt") == 0) *out_cond = COND_GT;
        else if (strcmp(cond, "le") == 0) *out_cond = COND_LE;
        else if (strcmp(cond, "al") == 0) *out_cond = COND_AL;
        else return false;
        return true;
    }

    // else we have a regular mnemonic we can look up
    return lookup_mnemonic(m, out_op, out_arity);
}

/**
 * Parse one instruction’s tokens into a new IRInstr.
 */

 static Operand parse_register(const char *tok) {
    Operand op = { .type = OP_TYPE_REG, .shift = SHIFT_NONE, .shift_amt = 0 };
    if (tok[0] == 'x' || tok[0] == 'w') {
        op.reg.is_64 = (tok[0] == 'x');
        if (strcmp(tok + 1, "zr") == 0) {
            op.reg.reg_no = 31;
        } else {
            op.reg.reg_no = atoi(tok + 1);
        }
    } else if (strcmp(tok, "sp") == 0) {
        op.reg.is_64 = true;
        op.reg.reg_no = 31;
    } else if (strcmp(tok, "wsp") == 0) {
        op.reg.is_64 = false;
        op.reg.reg_no = 31;
    }
    return op;
}

static Operand parse_immediate(const char *tok) {
    Operand op = { .type = OP_TYPE_IMM, .shift = SHIFT_NONE, .shift_amt = 0 };
    if (tok[0] == '#') {
        if (strstr(tok, "0x")) {
            sscanf(tok + 1, "%lx", (unsigned long *)&op.imm);
        } else {
            sscanf(tok + 1, "%ld", &op.imm);
        }
    }
    return op;
}

static Operand parse_label(const char *tok) {
    Operand op = { .type = OP_TYPE_LABEL, .shift = SHIFT_NONE, .shift_amt = 0 };
    op.label = strdup(tok);
    return op;
}

static Operand parse_mem_operand(const char *tok) {
    Operand op = { .type = OP_TYPE_MEM };
    char base[16] = {0}, index[16] = {0}, label[64] = {0};
    int offset = 0;

    if (tok[0] == '=') {
        // Literal pool: =label
        op.mem.mode = AM_LITERAL;
        op.mem.label = strdup(tok + 1);
        return op;
    }

    if (tok[0] == '[') {
        // Memory operand
        if (strchr(tok, ']') == NULL) {
            fprintf(stderr, "Invalid memory operand: %s\n", tok);
            return op;
        }

        // Normalize input by stripping brackets and ! or comma/offset
        // Examples:
        //   [x0]            → base=x0
        //   [x0, #4]        → base=x0, offset=4
        //   [x0, x1]        → base=x0, index=x1
        //   [x0, #4]!       → base=x0, offset=4, mode=PRE_INDEX
        //   [x0], #4        → base=x0, offset=4, mode=POST_INDEX

        if (strchr(tok, ']') < strchr(tok, '!')) {
            // Pre-index: [x0, #4]!
            sscanf(tok, "[%15[^,], #%d]!", base, &offset);
            op.mem.mode = AM_PRE_INDEX;
            op.mem.offset = offset;
        } else if (strchr(tok, ']') && strstr(tok, "],")) {
            // Post-index: [x0], #4
            sscanf(tok, "[%15[^]]], #%d", base, &offset);
            op.mem.mode = AM_POST_INDEX;
            op.mem.offset = offset;
        } else if (strchr(tok, ',') && strchr(tok, '#')) {
            // Unsigned offset: [x0, #4]
            sscanf(tok, "[%15[^,], #%d]", base, &offset);
            op.mem.mode = AM_UNSIGNED;
            op.mem.offset = offset;
        } else if (strchr(tok, ',') && !strchr(tok, '#')) {
            // Register offset: [x0, x1]
            sscanf(tok, "[%15[^,], %15[^]]]", base, index);
            op.mem.mode = AM_REG_OFFSET;
        } else {
            // Simple [x0]
            sscanf(tok, "[%15[^]]]", base);
            op.mem.mode = AM_UNSIGNED;
            op.mem.offset = 0;
        }

        // Parse base reg
        Operand base_op = parse_register(base);
        op.mem.base_reg = base_op.reg.reg_no;

        // Parse index reg if present
        if (index[0]) {
            Operand idx_op = parse_register(index);
            op.mem.index_reg = idx_op.reg.reg_no;
        }

        return op;
    }

    return (Operand){0}; // Fallback
}


static Operand parse_operand(const char *tok) {
    if (tok[0] == '#') return parse_immediate(tok); // if it is immediate
    if (tok[0] == '=' || tok[0] == '[') return parse_mem_operand(tok); // if it is memory
    if (tok[0] == 'x' || tok[0] == 'w' || strcmp(tok, "sp") == 0 || strcmp(tok, "wsp") == 0) // if it is a register
        return parse_register(tok);
    return parse_label(tok); // assume label if not immediate or register
}

IRInstr *parse_ir(char **tokens, int count, uint32_t address) {
    IRInstr *I = calloc(1, sizeof *I);
    I->address = address;

    // 1) determine opcode, cond, arity
    if (!mnemonic_to_opcode(tokens[0], &I->opcode, &I->cond, (int*)&I->num_ops)) {
        fprintf(stderr, "Unknown mnemonic: %s\n", tokens[0]);
        free(I);
        return NULL;
    }

    // 2) loop over operands 1..num_ops and fill I->ops[i]
    //    use helper parse_operand(tokens[idx++], &I->ops[i]);

     for (int i = 0; i < I->num_ops; i++) {
        I->ops[i] = parse_operand(tokens[i + 1]); // operands follow the mnemonic
    }

    return I;
}

/**
 * Free an IRInstr and its internal strings.
 */
void free_ir(IRInstr *instr) {
    for (int i = 0; i < instr->num_ops; i++) {
        Operand *op = &instr->ops[i];
        if (op->type == OP_TYPE_LABEL) {
            free(op->label);
        }
        if (op->type == OP_TYPE_MEM && op->mem.mode == AM_LITERAL) {
            free(op->mem.label);
        }
    }
    free(instr);
}
