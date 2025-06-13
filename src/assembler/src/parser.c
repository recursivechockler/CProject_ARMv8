

// src/parser.c
// ─────────────────
// Builds an IRInstr from tokens and known address, tearing down when done.

#include "parser.h"
#include <stdlib.h>
#include <string.h>

// Map string mnemonic → Opcode+CondCode and operand count
static bool mnemonic_to_opcode(const char *m, Opcode *out_op, CondCode *out_cond, int *out_arity) {
    // TODO: strcmp chains or lookup table:
    //   if (strcmp(m,"add")==0) { *out_op=OP_ADD; *out_arity=3; return true; }
    //   if (strcmp(m,"b.eq")==0) { *out_op=OP_B_COND; *out_cond=COND_EQ; *out_arity=1; return true; }
    return false;
}

/**
 * Parse one instruction’s tokens into a new IRInstr.
 */
IRInstr *parse_ir(char **tokens, int count, uint32_t address) {
    IRInstr *I = calloc(1, sizeof *I);
    I->address = address;

    // 1) determine opcode, cond, arity
    if (!mnemonic_to_opcode(tokens[0], &I->opcode, &I->cond, (int*)&I->num_ops)) {
        // unknown mnemonic → handle error
    }

    // 2) loop over operands 1..num_ops and fill I->ops[i]
    //    use helper parse_operand(tokens[idx++], &I->ops[i]);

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
