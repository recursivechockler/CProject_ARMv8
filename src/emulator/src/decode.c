#include "decode.h"
#include <stdbool.h>

static inline int32_t bits(int32_t w, int hi, int lo) {
    return (w >> lo) & ((1u << (hi - lo + 1)) - 1);
}

void setGroup(int32_t raw, DecodedInstruction* d) {
    int32_t op0 = bits(raw, 28, 25);

    if      (raw == 0x8a000000u)       d->group = HALT;
    else if ((op0 & 0b1110) == 0b1000) d->group = DP_IMM;
    else if ((op0 & 0b0111) == 0b0101) d->group = DP_REG;
    else if ((op0 & 0b0101) == 0b0100) d->group = LOAD_STORE;
    else if ((op0 & 0b1110) == 0b1010) d->group = BRANCH;
    else                               d->group = UNKNOWN;
}

void read_dp_imm(int32_t raw, DecodedInstruction* d) {
    d->sf       = bits(raw, 31, 31);
    int32_t opi = bits(raw, 24, 22);

    // Arithmetic
    if (opi == 0b010) {
        switch (bits(raw, 30, 29)) {
            case 0b00: d->immopc = OP_ADD;  break;
            case 0b01: d->immopc = OP_ADDS; break;
            case 0b10: d->immopc = OP_SUB;  break;
            case 0b11: d->immopc = OP_SUBS; break;
        }
        d->shift      = bits(raw, 22, 22);

        int32_t imm12 = bits(raw, 21, 10);
        d->imm        = d->shift ? ((uint64_t)imm12 << 12) : imm12;
        d->Rn         = bits(raw, 9, 5);
        d->Rd         = bits(raw, 4, 0);
    }

    // Wide move
    else if (opi == 0b101) {
        int32_t hw    = bits(raw, 22, 21);
        int32_t imm16 = bits(raw, 20, 5);
        int64_t op    = (int64_t)imm16 << (hw * 16);
        d->imm        = op;
        d->Rd         = bits(raw, 4, 0);

        switch(bits(raw, 30, 29)) {
            case 0b00: d->immopc = OP_MOVN; break;
            case 0b10: d->immopc = OP_MOVZ; break;
            case 0b11: d->immopc = OP_MOVK; break;
        }
    }

    else {
        d->group = UNKNOWN;
    }
}

void read_dp_reg(int32_t raw, DecodedInstruction* d) {
    d->sf        = bits(raw, 31, 31);
    int32_t opc  = bits(raw, 30, 29);
    int32_t M    = bits(raw, 28, 28);
    int32_t opr4 = bits(raw, 24, 24);
    int32_t opr0 = bits(raw, 21, 21);

    d->Rm           = bits(raw, 20, 16);
    d->shift_type   = (ShiftType)bits(raw, 23, 22);
    d->shift_amount = bits(raw, 15, 10);
    d->Rn_r         = bits(raw, 9, 5);
    d->Rd_r         = bits(raw, 4, 0);

    if (M == 1 && bits(raw, 24, 21) == 0b1000) {
        int32_t X = bits(raw, 21, 21);
        d->regopc = X ? ROP_MSUB : ROP_MADD;
    }

    else if (M == 0 && opr4 == 1 && opr0 == 0) {
        switch (opc) {
            case 0b00: d->regopc = ROP_ADD;  break;
            case 0b01: d->regopc = ROP_ADDS; break;
            case 0b10: d->regopc = ROP_SUB;  break;
            case 0b11: d->regopc = ROP_SUBS; break;
        }
    }

    else if (M == 0 && opr4 == 0) {
        bool N = (opr0 != 0);
        switch (opc) {
            case 0b00: d->regopc = N ? ROP_BIC  : ROP_AND;  break;
            case 0b01: d->regopc = N ? ROP_ORN  : ROP_ORR;  break;
            case 0b10: d->regopc = N ? ROP_EON  : ROP_EOR;  break;
            case 0b11: d->regopc = N ? ROP_BICS : ROP_ANDS; break;
        }
    }

    else {
        d->group = UNKNOWN;
    }
}

void read_load_store(int32_t raw, DecodedInstruction* d) {


    d->sf = bits(raw, 30, 30);
    d->Rt = bits(raw, 0,4);

    // Load Literal case (extract simm19)
    if (bits(raw,31,31) == 0b0) {
        d->adressing_mode = LITERAL;
        d->simm19 = (int32_t)(bits(raw,5,23) << 13) >> 13;
    }

    // Single Data Transfer case (extract xn)
    else {
        d->L      = bits(raw, 22, 22);
        d->SDT_xn = bits(raw,5,9);

        // Unsigned Offset case (checking if U bit ==1) (extract imm12)
        if (bits(raw,24,24) == 0b1) {

            d->adressing_mode = UNSIGNED_OFFSET;
            d->imm12 = bits(raw, 10, 21);

        }

        // Pre/Post index caes (if the 21st bit is 0) (extract simm9)
        else if (bits(raw,21,21) == 0b0) {

            d->simm9 = (int32_t)(bits(raw, 12, 20) << 23) >> 23;

            // PRE index (checking the I bit == 1)
            if (bits(raw, 11, 11) == 0b1) {
                d->adressing_mode = PRE_INDEXED;    
            }
            
            // POST indexed
            else {
                d->adressing_mode = POST_INDEXED;
            }
        }
        
        // Register Offset (extract xm )
        else {
            d->adressing_mode = REGISTER_OFFSET;
            d->xm = bits(raw,16,20);
        }
        
    }
    
    // Needs to be implemented
    // add fields for (single data transfer, load literal) decoded instruction
    // use 31st bit to determine if (signle data transfer or load literal)
    // set the fields in the read load store function according to the type
    // create shifting function (three parameters: 32/64 bit mode, lsl,lsr,asr,ror, raw 64 bit integer)
}

void read_branch(int32_t raw, DecodedInstruction* d) {
    int8_t type = bits(raw, 30, 31);
    d->condition = AL;
    switch (type) {
        case 0b00:
            d->offset = (bits(raw, 0, 25) << (64 - 26) 
                >> (64 - 26)) * 4;
            d->branchType = OFFSET;
            break;
        case 0b01:
            d->condition = (Condition)bits(raw, 0, 3);
            d->offset = (bits(raw, 5, 23) << (64 - 19)
                >> (64 - 19)) * 4;
            d->branchType = OFFSET;
            break;
        case 0b11:
            d->XnB = bits(raw, 5, 9);
            d->branchType = DIRECT;
            break;
    }
}

DecodedInstruction decode(int32_t raw) {
    DecodedInstruction d = {0};

    setGroup(raw, &d);
    
    switch(d.group) {
        case DP_IMM:     read_dp_imm(raw, &d);     break;
        case DP_REG:     read_dp_reg(raw, &d);     break;
        case LOAD_STORE: read_load_store(raw, &d); break;
        case BRANCH:     read_branch(raw, &d);     break;
        case HALT:                                 break;
        case UNKNOWN:                              break;
    }

    return d;
}