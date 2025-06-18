// src/encoder.c
#include "encoder.h"
#include <string.h>
#include <stdbool.h>
#include <stdio.h>

// helpers to mask and shift
#define BITS(val, hi, lo)  (((val) & (((1ULL<<(hi-lo+1)))-1)) << (lo))
#define SEXT(val, bits)    ((int64_t)(val) << (64-(bits))) >> (64-(bits))

uint32_t encode_ir(const IRInstr *I) {
    uint32_t w = 0;
    uint32_t sf = I->ops[0].reg.is_64 ? 1 : 0;
    switch (I->opcode) {
      // ---- Data-Processing, Immediate (ADD/ADDS/SUB/SUBS)  
      case OP_CMP: case OP_CMN: {
        bool is_cmn = (I->opcode == OP_CMN);
        uint32_t opS  = is_cmn ? 0b01 : 0b11;  // bits[30:29]

        if (I->ops[1].type == OP_TYPE_IMM) {
            uint32_t imm = (uint32_t)I->ops[1].imm & 0xFFF;
            uint32_t sh  = (I->ops[1].shift_amt == 12);
            w = (sf << 31)
              | (opS << 29)
              | (0b100 << 26)     /* Data-Processing Immediate */
              | (0b010 << 23)     /* Add/Sub */
              | (sh   << 22)
              | (imm  << 10)
              | (I->ops[0].reg.reg_no << 5)
              | 31;               /* Rd = ZR */
        } else {
            const uint32_t opcode_reg = 0b1011;   /* bits[27:24] */
            uint32_t op   = is_cmn ? 0 : 1;       /* 0=ADD (CMN), 1=SUB (CMP) */
            uint32_t S    = 1;
            uint32_t shift_code = 0;
            switch (I->ops[1].shift) {
                case SHIFT_NONE: shift_code = 0; break;
                case LSL:        shift_code = 0; break;
                case LSR:        shift_code = 1; break;
                case ASR:        shift_code = 2; break;
                case ROR:        shift_code = 3; break;
                default:         shift_code = 0; break;
            }
            uint32_t imm6 = (uint32_t)I->ops[1].shift_amt & 0x3F;
            uint32_t rm   = I->ops[1].reg.reg_no;
            uint32_t rn   = I->ops[0].reg.reg_no;
            w = (sf << 31)
              | (op << 30)
              | (S  << 29)
              | (opcode_reg << 24)
              | (shift_code  << 22)
              | (rm          << 16)
              | (imm6        << 10)
              | (rn          << 5)
              | 31;
        }
        break;
    }
        case OP_ADD: case OP_ADDS:
    case OP_SUB: case OP_SUBS: {
        uint32_t sf    = I->ops[0].reg.is_64 ? 1 : 0;
        uint32_t op    = (I->opcode==OP_SUB  || I->opcode==OP_SUBS ) ? 1 : 0;
        uint32_t Sflag = (I->opcode==OP_ADDS || I->opcode==OP_SUBS) ? 1 : 0;

        if (I->ops[2].type == OP_TYPE_IMM) {
            // immediate form (12-bit, optional shift by 12)
            uint32_t imm  = (uint32_t)I->ops[2].imm & 0xFFF;
            uint32_t sh   = (I->ops[2].shift_amt == 12) ? 1 : 0;

            w = (sf    << 31)
              | (op    << 30)
              | (Sflag << 29)    // ← ensure the 'adds' sets the S bit
              | (0b100 << 26)    // Data-Processing Immediate
              | (0b010 << 23)    // Add/Sub
              | (sh   << 22)
              | (imm  << 10)
              | (I->ops[1].reg.reg_no << 5)
              |  I->ops[0].reg.reg_no;
        } else {
            // your existing shifted-register arm, unchanged
            const uint32_t opcode_reg = 0b1011;
            uint32_t shift_code = 0;
            switch (I->ops[2].shift) {
                case SHIFT_NONE: shift_code = 0; break;
                case LSL:        shift_code = 0; break;
                case LSR:        shift_code = 1; break;
                case ASR:        shift_code = 2; break;
                case ROR:        shift_code = 3; break;
                default:         shift_code = 0; break;
            }
            uint32_t imm6 = (uint32_t)I->ops[2].shift_amt & 0x3F;
            w = (sf         << 31)
              | (op         << 30)
              | (Sflag      << 29)
              | (opcode_reg << 24)
              | (shift_code << 22)
              | (I->ops[2].reg.reg_no  << 16)
              | (imm6       << 10)
              | (I->ops[1].reg.reg_no  <<  5)
              |  I->ops[0].reg.reg_no;
        }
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
        // SF = 1 for 64-bit, 0 for 32-bit
        uint32_t sf = I->ops[0].reg.is_64 ? 1 : 0;

        // --- All ANDS (tst + ands) ---
        if (I->opcode == OP_ANDS) {
            // 2-operand ANDS → TST: Rd = ZR, no shift
            if (I->num_ops == 2) {
                uint32_t Rn = I->ops[0].reg.reg_no;
                uint32_t Rm = I->ops[1].reg.reg_no;
                w = BITS(sf,31,31)
                  | BITS(0b11,30,29)       // opc = ANDS
                  | BITS(0,28,28)          // M = 0
                  | BITS(0b101,27,25)
                  | BITS(0,24,24)
                  | BITS(0,23,22)          // shift = LSL #0
                  | BITS(0,21,21)          // N = 0
                  | BITS(Rm,20,16)
                  | BITS(0,15,10)          // imm6 = 0
                  | BITS(Rn,9,5)
                  | BITS(31,4,0);          // Rd = ZR
            }
            // 3-operand ANDS → Rd = dest reg, with shift and imm6
            else {
                uint32_t Rn = I->ops[1].reg.reg_no;
                uint32_t Rm = I->ops[2].reg.reg_no;
                // shift type to bits[23:22]
                uint32_t shift;
                switch (I->ops[2].shift) {
                    case SHIFT_NONE: shift = 0; break;
                    case LSL:        shift = 0; break;
                    case LSR:        shift = 1; break;
                    case ASR:        shift = 2; break;
                    case ROR:        shift = 3; break;
                    default:         shift = 0; break;
                }
                uint32_t imm6 = I->ops[2].shift_amt & 0x3F;
                uint32_t Rd   = I->ops[0].reg.reg_no;
                w = BITS(sf,31,31)
                  | BITS(0b11,30,29)       // opc = ANDS
                  | BITS(0,28,28)          // M = 0
                  | BITS(0b101,27,25)
                  | BITS(0,24,24)
                  | BITS(shift,23,22)
                  | BITS(0,21,21)          // N = 0
                  | BITS(Rm,20,16)
                  | BITS(imm6,15,10)
                  | BITS(Rn,9,5)
                  | BITS(Rd,4,0);
            }
            break;
        }

        // --- MADD / MSUB ---
        if (I->opcode == OP_MADD || I->opcode == OP_MSUB) {
            uint32_t Rm = I->ops[2].reg.reg_no;
            uint32_t Ra = I->ops[3].reg.reg_no;
            uint32_t Rn = I->ops[1].reg.reg_no;
            uint32_t Rd = I->ops[0].reg.reg_no;
            w = BITS(sf,31,31)
              | BITS(0b00,30,29)      // opc = 00
              | BITS(1,28,28)         // M = 1
              | BITS(0b101,27,25)
              | BITS(0b1000,24,21)    // opr field
              | BITS(Rm,20,16)
              | BITS(Ra,15,10)
              | BITS(Rn,9,5)
              | BITS(Rd,4,0);
            break;
        }

        // --- Other logical / logical-set-flags (AND, ORR, EOR, BIC, ORN, EON, BICS) ---
        uint32_t opc, N;
        switch (I->opcode) {
            case OP_AND:  opc = 0b00; N = 0; break;
            case OP_ORR:  opc = 0b01; N = 0; break;
            case OP_EOR:  opc = 0b10; N = 0; break;
            case OP_BIC:  opc = 0b00; N = 1; break;
            case OP_ORN:  opc = 0b01; N = 1; break;
            case OP_EON:  opc = 0b10; N = 1; break;
            case OP_BICS: opc = 0b00; N = 1; break;
            default:      opc = 0b00; N = 0; break;
        }
        uint32_t shift = 0;
        switch (I->ops[2].shift) {
            case SHIFT_NONE: shift = 0; break;
            case LSL:        shift = 0; break;
            case LSR:        shift = 1; break;
            case ASR:        shift = 2; break;
            case ROR:        shift = 3; break;
            default:         shift = 0; break;
        }
        uint32_t imm6 = I->ops[2].shift_amt & 0x3F;
        uint32_t Rm   = I->ops[2].reg.reg_no;
        uint32_t Rn   = I->ops[1].reg.reg_no;
        uint32_t Rd   = I->ops[0].reg.reg_no;
        w = BITS(sf,31,31)
          | BITS(opc,30,29)
          | BITS(0,28,28)         // M = 0
          | BITS(0b101,27,25)
          | BITS(0,24,24)
          | BITS(shift,23,22)
          | BITS(N,21,21)
          | BITS(Rm,20,16)
          | BITS(imm6,15,10)
          | BITS(Rn,9,5)
          | BITS(Rd,4,0);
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
    bool is_load = (I->opcode == OP_LDR);
    uint32_t sf  = I->ops[0].reg.is_64 ? 1 : 0;
    uint32_t rt  = I->ops[0].reg.reg_no;
    Operand mem  = I->ops[1];

    if (mem.type == OP_TYPE_IMM) {
        // === Literal Load === (PC-relative)
        int32_t off19 = ((int32_t)mem.imm - (int32_t)I->address) >> 2;
        uint32_t simm = (uint32_t)(off19 & 0x7FFFF);
        w = (sf << 30)
          | (0b011000 << 24)
          | (simm << 5)
          | rt;
        break;
    }

    uint32_t rn = mem.mem.base_reg;

    switch (mem.mem.mode) {
        case AM_UNSIGNED: {
          printf("UNSIGNEDINDEX");
            // === Unsigned Offset ===
            uint32_t imm12 = (sf ? mem.mem.offset / 8 : mem.mem.offset / 4) & 0xFFF;
            uint32_t L = is_load ? 1 : 0;
            w = BITS(0b1, 31, 31)
              | BITS(sf, 30, 30)
              | BITS(0b1110010, 29, 23)
              | BITS(L, 22, 22)
              | BITS(imm12, 21, 10)
              | BITS(rn, 9, 5)        
              | BITS(rt, 4, 0);    
            break;
        }

        case AM_PRE_INDEX: {
            // === Pre-indexed ===
            printf("PREINDEX");
            int32_t simm9 = mem.mem.offset & 0x1FF; // signed 9-bit
            uint32_t L = is_load ? 1 : 0;
            w = BITS(0b1, 31, 31)
              | BITS(sf, 30, 30)
              | BITS(0b1110000, 29, 23)    
              | BITS(L, 22, 22)      
              | BITS(0b0, 21, 21)          
              | BITS(simm9, 20, 12)    
              | BITS(0b11, 11, 10)   
              | BITS(rn, 9, 5)        
              | BITS(rt, 4, 0);            
            break;
        }

        case AM_POST_INDEX: {
          printf("POSTINDEX");
            // === Post-indexed ===
            int32_t simm9 = mem.mem.offset & 0x1FF; // signed 9-bit
            uint32_t L = is_load ? 1 : 0;
            w = BITS(0b1, 31, 31)
              | BITS(sf, 30, 30)
              | BITS(0b1110000, 29, 23)    
              | BITS(L, 22, 22)      
              | BITS(0b0, 21, 21)          
              | BITS(simm9, 20, 12)    
              | BITS(0b01, 11, 10)   
              | BITS(rn, 9, 5)        
              | BITS(rt, 4, 0);     
            break;
        }

        case AM_REG_OFFSET: {
          printf("REGINDEX");
    uint32_t rm = mem.mem.index_reg;   // x22 → 22
    uint32_t L = is_load ? 1 : 0;

    w = BITS(0b1, 31, 31)
      | BITS(sf, 30, 30)
      | BITS(0b1110000, 29, 23)    
      | BITS(L, 22, 22)      
      | BITS(0b1, 21, 21)          
      | BITS(rm, 20, 16)              
      | BITS(0b011010, 15, 10)       
      | BITS(rn, 9, 5)        
      | BITS(rt, 4, 0);            
    break;
}


        default:
            // Unsupported mode
            fprintf(stderr, "Unsupported memory addressing mode\n");
            break;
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
