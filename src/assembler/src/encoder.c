// src/encoder.c
#include "encoder.h"
#include <string.h>
#include <stdbool.h>

// helpers to mask and shift
#define BITS(val, hi, lo)  (((val) & (((1ULL<<(hi-lo+1)))-1)) << (lo))
#define SEXT(val, bits)    ((int64_t)(val) << (64-(bits))) >> (64-(bits))

uint32_t encode_ir(const IRInstr *I) {
    uint32_t w = 0;
    uint32_t sf = I->ops[0].type==OP_TYPE_REG && I->ops[0].reg.is_64 ? 1 : 1; // all our ops are X-reg for 64-bit
    switch (I->opcode) {
      // ---- Data-Processing, Immediate (ADD/ADDS/SUB/SUBS)  
      case OP_ADD: case OP_ADDS:
      case OP_SUB: case OP_SUBS: {
        bool set_flags = (I->opcode==OP_ADDS||I->opcode==OP_SUBS);
        uint32_t opc = (I->opcode==OP_SUB||I->opcode==OP_SUBS) ? 0b10 : 0b00;
        if (set_flags) opc |= 0b01;
        uint64_t imm = I->ops[2].imm;
        uint32_t sh   = I->ops[2].shift_amt==12 ? 1 : 0;
        uint32_t rn   = I->ops[1].reg.reg_no;
        uint32_t rd   = I->ops[0].reg.reg_no;
        w = BITS(sf, 31,31)
          | BITS(opc,30,29)
          | BITS(0b100,28,26)           // 1 0 0
          | BITS(0b010,25,23)           // opi = Arithmetic
          | BITS(sh,22,22)
          | BITS(imm,21,10)
          | BITS(rn,9,5)
          | BITS(rd,4,0);
        break;
      }

      // ---- Wide-Move (MOVZ/MOVN/MOVK)  :contentReference[oaicite:1]{index=1}
      case OP_MOVZ: case OP_MOVN: case OP_MOVK: {
        uint32_t opc = I->opcode==OP_MOVN ? 0b00
                     : I->opcode==OP_MOVZ ? 0b10
                     :                     0b11;
        uint32_t hw  = I->ops[1].shift_amt / 16;   // shift_amt is multiple of 16
        uint64_t imm = I->ops[1].imm & 0xFFFF;
        uint32_t rd  = I->ops[0].reg.reg_no;
        w = BITS(sf,31,31)
          | BITS(opc,30,29)
          | BITS(0b100,28,26)            // 1 0 0
          | BITS(0b101,25,23)            // opi = Wide Move
          | BITS(hw,22,21)
          | BITS(imm,20,5)
          | BITS(rd,4,0);
        break;
      }

      // ---- Data-Processing, Register (AND/ANDS/ORR/EOR/BIC/EON)  :contentReference[oaicite:2]{index=2}
      // and Multiply (MADD/MSUB)
      case OP_AND: case OP_ANDS:
      case OP_ORR: case OP_EOR:
      case OP_BIC: case OP_EON:
      case OP_BICS:
      case OP_MADD: case OP_MSUB: {
        bool is_mul   = (I->opcode==OP_MADD||I->opcode==OP_MSUB);
        uint32_t M    = is_mul ? 1 : 0;
        uint32_t opc  = 0;
        uint32_t opr  = 0;
        if (is_mul) {
          // MADD/MSUB: opc=00, opr=1000, bits21-20 are Ra
          opc = 0b00;
          opr = 0b1000;
        } else {
          // logical ops
          uint32_t opv = (I->opcode==OP_AND||I->opcode==OP_ANDS) ? 0b00
                     : (I->opcode==OP_ORR)   ? 0b01
                     : (I->opcode==OP_EOR)   ? 0b10 : 0b00;
          bool N = (I->opcode==OP_BIC||I->opcode==OP_EON||I->opcode==OP_BICS);
          opc = opv;
          opr = (0<<3)|(0/*shift*/<<2)|N;
        }
        uint32_t amt   = I->ops[2].shift_amt;
        uint32_t rm    = I->ops[2].reg.reg_no;
        uint32_t rn    = I->ops[1].reg.reg_no;
        uint32_t rd    = I->ops[0].reg.reg_no;
        uint32_t ra    = is_mul ? I->ops[3].reg.reg_no : 0;
        w = BITS(sf,31,31)
          | BITS(opc,30,29)
          | BITS(M,28,28)
          | BITS(0b101,27,25)
          | BITS(opr,24,21)
          | BITS(rm,20,16)
          | BITS(amt,15,10)
          | BITS(rn,9,5)
          | BITS(rd,4,0)
          | (is_mul ? BITS(ra,11,10) : 0);
        break;
      }

      // ---- Branches  :contentReference[oaicite:3]{index=3}
      case OP_B: {
        int32_t imm  = ((int32_t)I->ops[0].imm - (int32_t)I->address) >> 2;
        w = BITS(0b000101,31,26)
          | BITS((uint32_t)imm & 0x03FFFFFF,25,0);
        break;
      }
      case OP_B_COND: {
        int32_t imm  = ((int32_t)I->ops[0].imm - (int32_t)I->address) >> 2;
        w = BITS(0b01010100,31,24)
          | BITS((uint32_t)(imm & 0x7FFFF),23,5)
          | BITS(I->cond,3,0);
        break;
      }
      case OP_BR: {
        uint32_t xn = I->ops[0].reg.reg_no;
        w = BITS(0b1101011,31,25)
          | BITS(xn,9,5)
          | 0;  // lower bits zero
        break;
      }

      // ---- Single Data Transfer (LDR/STR)  :contentReference[oaicite:4]{index=4}
      case OP_LDR: case OP_STR: {
        bool is_load = (I->opcode==OP_LDR);
        uint32_t L   = is_load ? 1 : 0;
        uint32_t U   = 1;  // unsigned offset only
        uint32_t sfb = I->ops[0].reg.is_64 ? 1 : 0;
        uint32_t rt  = I->ops[0].reg.reg_no;
        uint32_t rn  = I->ops[1].mem.base_reg;
        uint32_t off = I->ops[1].mem.offset;
        if (I->ops[1].mem.mode == AM_LITERAL) {
          int32_t imm = ((int32_t)I->ops[1].mem.offset - (int32_t)I->address) >> 2;
          w = BITS(0b001110,31,26)
            | BITS(sfb,22,22)
            | BITS((uint32_t)(imm & 0x7FFFF),5,5)  // simm19
            | BITS(rt,4,0);
        } else {
          uint32_t imm12 = rt && sfb ? off/8 : off/4;
          w = BITS(1,31,31)
            | BITS(sfb,30,30)
            | BITS(0b1110010,29,23)
            | BITS(U,23,23)
            | BITS(L,22,22)
            | BITS(imm12,21,10)
            | BITS(rn,9,5)
            | BITS(rt,4,0);
        }
        break;
      }

      // ---- .int pseudo-op
      case OP_INT:
        w = (uint32_t)I->ops[0].imm;
        break;

      default:
        // unknown: leave 0
        break;
    }
    return w;
}
