
// src/encoder.c
// ─────────────────
// Packs fields from IRInstr into the 32-bit instruction word.

#include "encoder.h"

uint32_t encode_ir(const IRInstr *instr) {
    uint32_t w = 0;
    // TODO:
    //   switch(instr->opcode):
    //     case OP_ADD:
    //       // set sf/opc/opcode bits, Rn, Rd, imm12, shift
    //     case OP_B_COND:
    //       // cond branches: encode cond in bits[3:0], offset in simm19
    //     case OP_INT:
    //       w = (uint32_t) instr->ops[0].imm;
    //       break;
    //     …
    return w;
}
