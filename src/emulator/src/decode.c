#include "decode.h"
#include <stdbool.h>

// simple inclusive‐range bit extractor
static inline uint32_t bits(uint32_t w, int hi, int lo) {
    return (w >> lo) & ((1u << (hi - lo + 1)) - 1);
}

void read_dp_immediate(uint32_t raw, DecodedInstruction* d) {}

void read_dp_register(uint32_t raw, DecodedInstruction* d) {
    d->opclass = DP_REG;

    uint8_t sf        = bits(raw, 31, 31);
    uint8_t opc       = bits(raw, 30, 29);
    uint8_t M         = bits(raw, 28, 28);
    uint8_t opr4      = bits(raw, 24, 24);  // top bit of opr[3]
    uint8_t opr0      = bits(raw, 21, 21);  // low bit of opr[0]
    uint8_t shift_ty  = bits(raw, 23, 22);
    uint8_t shift_amt = bits(raw, 15, 10);
    uint8_t rm        = bits(raw, 20, 16);
    uint8_t rn        = bits(raw,  9,  5);
    uint8_t rd        = bits(raw,  4,  0);

    d->sf           = sf;
    d->Rd           = rd;
    d->Rn           = rn;
    d->Rm           = rm;
    d->shift_type   = (ShiftType)shift_ty;
    d->shift_amount = shift_amt;

    if (M == 0 && opr4 == 1 && opr0 == 0) {
        switch (opc) {
          case 0b00: d->opcode = ADD;  break;
          case 0b01: d->opcode = ADDS; break;
          case 0b10: d->opcode = SUB;  break;
          case 0b11: d->opcode = SUBS; break;
        }

    } else if (M == 0 && opr4 == 0) {
        bool N = (opr0 != 0);
        switch (opc) {
          case 0b00: d->opcode = N ? BIC  : AND;  break;
          case 0b01: d->opcode = N ? ORN  : ORR;  break;
          case 0b10: d->opcode = N ? EON  : EOR;  break;
          case 0b11: d->opcode = N ? BICS : ANDS; break;
        }

    } else if (M == 1 && bits(raw,24,21) == 0b1000) {
        uint8_t X  = opr0;
        uint8_t ra = bits(raw, 16, 20);
        d->Ra      = ra;
        d->opcode  = (X==0 ? MADD : MSUB);

    }
}

void read_single_data_transfer(uint32_t raw, DecodedInstruction* d) {}
void read_load_literal(uint32_t raw, DecodedInstruction* d) {}
void read_branch(uint32_t raw, DecodedInstruction* d) {}

DecodedInstruction decode(uint32_t raw) {
    DecodedInstruction d = {0};

    // Case: DP (Immediate)
    if (bits(raw, 28, 26) == 0b100) read_dp_immediate(raw, &d);

    // Case: DP (Register)
    else if (bits(raw, 27, 25) == 0b101) read_dp_register(raw, &d);
    
    // Case: Single Data Transfer
    else if (bits(raw, 29, 26) == 0b1110) read_single_data_transfer(raw, &d);
    
    // Case: Load Literal
    else if (bits(raw, 29, 26) == 0b0110) read_load_literal(raw, &d);

    // Branch
    else if (bits(raw, 29, 26) == 0b0101) read_branch(raw, &d);

    return d;
}