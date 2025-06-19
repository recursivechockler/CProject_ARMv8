// src/encoder.c
#include "encoder.h"
#include <string.h>
#include <stdbool.h>
#include <stdio.h>

// Helper macro to mask a value and shift it to its correct position in the instruction word.
// It isolates bits from 'val' between 'hi' and 'lo' (inclusive) and moves them to position 'lo'.
#define BITS(val, hi, lo)  (((val) & (((1ULL<<(hi-lo+1)))-1)) << (lo))
// Helper macro to perform sign extension on a value with a specific number of bits.
#define SEXT(val, bits)    ((int64_t)(val) << (64-(bits))) >> (64-(bits))

/**
 * @brief Encodes an Intermediate Representation (IR) instruction into its 32-bit ARM64 machine code equivalent.
 * * @param I A pointer to the constant IRInstr structure to be encoded.
 * @return The 32-bit encoded machine instruction.
 */
uint32_t encode_ir(const IRInstr *I) {
    // Initialize the 32-bit instruction word to be built.
    uint32_t w = 0;
    // Determine the size flag (sf): 1 for 64-bit operations (X registers), 0 for 32-bit (W registers).
    // This is typically determined by the first operand, which is usually the destination register.
    uint32_t sf = I->ops[0].reg.is_64 ? 1 : 0;

    // Encode the instruction based on its opcode.
    switch (I->opcode) {
      // ---- Data-Processing, Immediate (for CMP/CMN) and Register (for ADD/SUB family) ----
      case OP_CMP: case OP_CMN: {
        bool is_cmn = (I->opcode == OP_CMN); // CMN is an ADD operation, CMP is a SUB.
        
        // This case handles both immediate and register forms of CMP/CMN.
        // CMP(S) and CMN(S) are aliases for SUBS and ADDS where the destination register (Rd) is the Zero Register (ZR).

        // Immediate form: ADD/SUB (immediate)
        if (I->ops[1].type == OP_TYPE_IMM) {
            uint32_t opS  = is_cmn ? 0b01 : 0b11;  // For immediate: ADDS=01 (CMN), SUBS=11 (CMP)
            uint32_t imm = (uint32_t)I->ops[1].imm & 0xFFF; // 12-bit immediate value
            uint32_t sh  = (I->ops[1].shift_amt == 12); // Optional left shift by 12
            
            w = (sf << 31)
              | (opS << 29)
              | (0b100 << 26)     /* Opcode group: Data-Processing Immediate */
              | (0b010 << 23)     /* Opcode sub-group: Add/Sub */
              | (sh   << 22)      // Shift bit
              | (imm  << 10)      // Immediate value
              | (I->ops[0].reg.reg_no << 5) // Rn (first source register)
              | 31;               /* Rd is set to R31, the Zero Register (ZR) */
        } 
        // Register form: ADD/SUB (shifted register)
        else {
            const uint32_t opcode_reg = 0b1011;   /* Opcode group: Data-Processing Register */
            uint32_t op   = is_cmn ? 0 : 1;       /* 0=ADD (for CMN), 1=SUB (for CMP) */
            uint32_t S    = 1;                    // S flag must be set for CMP/CMN
            
            // Determine the shift type code.
            uint32_t shift_code = 0;
            switch (I->ops[1].shift) {
                case SHIFT_NONE: shift_code = 0; break;
                case LSL:        shift_code = 0; break;
                case LSR:        shift_code = 1; break;
                case ASR:        shift_code = 2; break;
                case ROR:        shift_code = 3; break;
                default:         shift_code = 0; break;
            }
            uint32_t imm6 = (uint32_t)I->ops[1].shift_amt & 0x3F; // 6-bit shift amount
            uint32_t rm   = I->ops[1].reg.reg_no; // Rm (second source register)
            uint32_t rn   = I->ops[0].reg.reg_no; // Rn (first source register)
            
            w = (sf << 31)
              | (op << 30)
              | (S  << 29)
              | (opcode_reg << 24)
              | (shift_code  << 22)
              | (rm          << 16)
              | (imm6        << 10)
              | (rn          << 5)
              | 31;                 /* Rd is set to R31, the Zero Register (ZR) */
        }
        break;
    }

    case OP_ADD: case OP_ADDS:
    case OP_SUB: case OP_SUBS: {
        uint32_t sf    = I->ops[0].reg.is_64 ? 1 : 0;
        // Determine the operation: 1 for SUB, 0 for ADD.
        uint32_t op    = (I->opcode==OP_SUB  || I->opcode==OP_SUBS ) ? 1 : 0;
        // Determine if flags should be set (ADDS/SUBS).
        uint32_t Sflag = (I->opcode==OP_ADDS || I->opcode==OP_SUBS) ? 1 : 0;

        // Immediate form (e.g., ADD Rd, Rn, #imm)
        if (I->ops[2].type == OP_TYPE_IMM) {
            uint32_t imm  = (uint32_t)I->ops[2].imm & 0xFFF; // 12-bit immediate
            uint32_t sh   = (I->ops[2].shift_amt == 12) ? 1 : 0; // Optional left shift by 12

            w = (sf    << 31)
              | (op    << 30)
              | (Sflag << 29)    // Set S bit for ADDS/SUBS to update flags
              | (0b100 << 26)    // Opcode group: Data-Processing Immediate
              | (0b010 << 23)    // Opcode sub-group: Add/Sub
              | (sh   << 22)     // Shift bit
              | (imm  << 10)     // Immediate value
              | (I->ops[1].reg.reg_no << 5) // Rn (source register)
              |  I->ops[0].reg.reg_no;      // Rd (destination register)
        } 
        // Register form (e.g., ADD Rd, Rn, Rm)
        else {
            const uint32_t opcode_reg = 0b1011; // Opcode group: Data-Processing Register
            uint32_t shift_code = 0;
            switch (I->ops[2].shift) {
                case SHIFT_NONE: shift_code = 0; break;
                case LSL:        shift_code = 0; break;
                case LSR:        shift_code = 1; break;
                case ASR:        shift_code = 2; break;
                case ROR:        shift_code = 3; break;
                default:         shift_code = 0; break;
            }
            uint32_t imm6 = (uint32_t)I->ops[2].shift_amt & 0x3F; // 6-bit shift amount
            w = (sf         << 31)
              | (op         << 30)
              | (Sflag      << 29)
              | (opcode_reg << 24)
              | (shift_code << 22)
              | (I->ops[2].reg.reg_no  << 16) // Rm (second source register)
              | (imm6       << 10)          // Shift amount
              | (I->ops[1].reg.reg_no  <<  5) // Rn (first source register)
              |  I->ops[0].reg.reg_no;       // Rd (destination register)
        }
        break;
    }

      // ---- Wide-Move (MOVZ/MOVN/MOVK) ----
      // Used to load 16-bit immediate values into a register.
      case OP_MOVZ: case OP_MOVN: case OP_MOVK: {
        // opc field distinguishes between MOVN (00), MOVZ (10), and MOVK (11).
        uint32_t opc = I->opcode==OP_MOVN ? 0b00
                     : I->opcode==OP_MOVZ ? 0b10
                     :                     0b11;
        // hw field indicates which 16-bit part of the register to modify (0-3).
        uint32_t hw  = I->ops[1].shift_amt / 16;
        uint64_t imm = I->ops[1].imm & 0xFFFF;   // The 16-bit immediate value.
        uint32_t rd  = I->ops[0].reg.reg_no;     // Destination register.
        w = BITS(sf,31,31)
          | BITS(opc,30,29)
          | BITS(0b100,28,26)            // Opcode group high bits
          | BITS(0b101,25,23)            // Opcode group low bits (opi = Wide Move)
          | BITS(hw,22,21)               // Half-word specifier
          | BITS(imm,20,5)               // 16-bit immediate value
          | BITS(rd,4,0);                // Destination register
        break;
      }

      // ---- Data-Processing, Register (Logical and Multiply-Add/Sub) ----
    case OP_AND: case OP_ANDS:
    case OP_ORR: case OP_EOR:
    case OP_BIC: case OP_EON:
    case OP_BICS:
    case OP_ORN: {
        uint32_t sf = I->ops[0].reg.is_64 ? 1 : 0;

        // Special case: ANDS with 2 operands is an alias for TST (Test bits).
        // TST is encoded as ANDS with the destination register Rd set to ZR.
        if (I->opcode == OP_ANDS) {
            if (I->num_ops == 2) { // This is the TST case
                uint32_t Rn = I->ops[0].reg.reg_no;
                uint32_t Rm = I->ops[1].reg.reg_no;
                uint32_t shift;
                uint32_t imm6 = I->ops[1].shift_amt & 0x3F;
                switch (I->ops[1].shift) {
                    case SHIFT_NONE: shift = 0; break;
                    case LSL:        shift = 0; break;
                    case LSR:        shift = 1; break;
                    case ASR:        shift = 2; break;
                    case ROR:        shift = 3; break;
                    default:         shift = 0; break;
                }
                w = BITS(sf,31,31)
                  | BITS(0b11,30,29)       // opc = ANDS
                  | BITS(0,28,28)          // M = 0 (part of opcode group)
                  | BITS(0b101,27,25)      // Opcode group
                  | BITS(0,24,24)
                  | BITS(shift,23,22)          // shift = LSL
                  | BITS(0,21,21)          // N = 0
                  | BITS(Rm,20,16)         // Second source register
                  | BITS(imm6,15,10)          // imm6 = 0
                  | BITS(Rn,9,5)           // First source register
                  | BITS(31,4,0);          // Rd = ZR (31) , ands zero rn op2 == tst rn op2
            }
            // Standard 3-operand ANDS instruction.
            else {
                uint32_t Rn = I->ops[1].reg.reg_no;
                uint32_t Rm = I->ops[2].reg.reg_no;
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
                  | BITS(shift,23,22)      // Shift type
                  | BITS(0,21,21)          // N = 0
                  | BITS(Rm,20,16)         // Second source register
                  | BITS(imm6,15,10)       // Shift amount
                  | BITS(Rn,9,5)           // First source register
                  | BITS(Rd,4,0);          // Destination register
            }
            break; // Finished with ANDS/TST
        }

        

        // Handle all other logical instructions (AND, ORR, EOR, BIC, ORN, EON).
        uint32_t opc, N; // opc and N fields determine the specific logical operation.
        if (I->opcode == OP_ORN) {
          printf("orn");
        }
        switch (I->opcode) {
            // N=0 for standard operations
            case OP_AND:  opc = 0b00; N = 0; break;
            case OP_ORR:  opc = 0b01; N = 0; break;
            case OP_EOR:  opc = 0b10; N = 0; break;
            // N=1 for negated-operand operations (BIC = AND NOT, ORN = OR NOT, etc.)
            case OP_BIC:  opc = 0b00; N = 1; break;
            case OP_ORN:  opc = 0b01; N = 1; printf("ran"); break;
            case OP_EON:  opc = 0b10; N = 1; break;
            // BICS is BIC that sets flags, handled by the S-bit (which isn't explicitly set here, assumes IR implies it)
            case OP_BICS: opc = 0b11; N = 1; break;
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
          | BITS(0,28,28)         // M = 0 (distinguishes logical from multiply)
          | BITS(0b101,27,25)     // Opcode group
          | BITS(0,24,24)
          | BITS(shift,23,22)     // Shift type
          | BITS(N,21,21)         // Negate bit
          | BITS(Rm,20,16)        // Second source register
          | BITS(imm6,15,10)      // Shift amount
          | BITS(Rn,9,5)          // First source register
          | BITS(Rd,4,0);         // Destination register
        break;
    }

    // mneg and mull aliases of madd and msub

    // Handle Multiply-Add and Multiply-Subtract instructions.
    case OP_MADD: case OP_MSUB:
    case OP_MNEG: case OP_MUL: {
          uint32_t Ra;
          uint32_t sf = I->ops[0].reg.is_64 ? 1 : 0;
          uint32_t Rm = I->ops[2].reg.reg_no; // Multiplicand register
          if (I->opcode == OP_MADD || OP_MSUB) {
            Ra = I->ops[3].reg.reg_no;
          }
          
          uint32_t Rn = I->ops[1].reg.reg_no; // Multiplier register
          uint32_t Rd = I->ops[0].reg.reg_no; // Destination register
          uint32_t x = 0;
          if (I->opcode == OP_MSUB || I->opcode == OP_MNEG) {
            x = 1;
          }
          if (I->opcode == OP_MNEG || I->opcode == OP_MUL) {
            Ra = 31;
          }
          printf("%d",Ra);
          
          w = BITS(sf,31,31)
            | BITS(0b00,30,29)      // opc = 00 for this format
            | BITS(1,28,28)         // M = 1 (distinguishes multiply from logical)
            | BITS(0b101,27,25)     // Opcode group
            | BITS(0b1000,24,21)    // opr field for MADD/MSUB
            | BITS(Rm,20,16)
            | BITS(x, 15, 15)
            | BITS(Ra,14,10)
            | BITS(Rn,9,5)
            | BITS(Rd,4,0);
          break; // Finished with MADD/MSUB
        


      }

      // ---- Branches ----
      case OP_B: { // Unconditional branch to a PC-relative label
        // Calculate the offset from the current instruction's address to the target address.
        // The result is divided by 4 because instructions are 4 bytes long.
        int32_t imm  = ((int32_t)I->ops[0].imm - (int32_t)I->address) >> 2;
        w = BITS(0b000101,31,26) // Opcode for unconditional branch (B)
          | BITS((uint32_t)imm & 0x03FFFFFF,25,0); // 26-bit signed immediate offset
        break;
      }
      case OP_B_COND: { // Conditional branch
        int32_t imm  = ((int32_t)I->ops[0].imm - (int32_t)I->address) >> 2;
        w = BITS(0b01010100,31,24) // Opcode for conditional branch (B.cond)
          | BITS((uint32_t)(imm & 0x7FFFF),23,5) // 19-bit signed immediate offset
          | BITS(I->cond,3,0);                  // 4-bit condition code (e.g., EQ, NE, GT)
        break;
      }
      case OP_BR: { // Unconditional branch to a register address
        uint32_t xn = I->ops[0].reg.reg_no; // The register holding the target address.
        w = BITS(0b1101011000011111000000,31,10) // Opcode for branch to register (BR)
          | BITS(xn,9,5)          // Rn register
          | 0;                    // Other bits are zero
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

      // cmp cmn
      // 

      default:
        // For any unhandled or unknown opcodes, encode as 0.
        // In ARM64, an all-zero instruction is permanently undefined (UD).
        break;
    }
    return w;
}
