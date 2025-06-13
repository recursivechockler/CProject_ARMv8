#include "../include/execute.h" //p
#include <stdio.h>
#include <stdlib.h>

static inline uint64_t apply_shift(uint64_t value, ShiftType type, uint8_t amount, uint8_t sf);
void execute_dp_imm(CPUState *cpu, DecodedInstruction *d);
void execute_dp_reg(CPUState *cpu, DecodedInstruction *d);
void execute_load_store(CPUState *cpu, DecodedInstruction *d);
bool execute_branch(CPUState *cpu, DecodedInstruction *d);

static inline void uint32_to_binstr(uint32_t v, char out[33]) {
    for (int i = 31; i >= 0; i--) {
        out[31 - i] = ((v >> i) & 1) ? '1' : '0';
    }
    out[32] = '\0';
}

void dump_registers_2(CPUState *cpu) {
    FILE *out = stdout;
    

    fprintf(out, "Registers:\n");
    for (int i = 0; i < 31; i++) {
        fprintf(out, "X%02d = %016llx\n", 
                i, (unsigned long long)cpu->regs[i]);
    }
    // PC
    fprintf(out, "PC  = %016llx\n", (unsigned long long)cpu->PC);

    // PSTATE flags in NZCV order
    fprintf(out, "PSTATE : ");
    fputc(cpu->pstate.N ? 'N' : '-', out);
    fputc(cpu->pstate.Z ? 'Z' : '-', out);
    fputc(cpu->pstate.C ? 'C' : '-', out);
    fputc(cpu->pstate.V ? 'V' : '-', out);
    fputc('\n', out);

    
}

void dump_memory_2(CPUState *cpu) {
    FILE *out = stdout;
    

    fprintf(out, "Non-zero memory:\n");
    // MEM_SIZE is 2*1024*1024 from state.h
    for (uint64_t addr = 0; addr < MEM_SIZE; addr += 4) {
        uint32_t w = mem_read32(cpu, addr);
        if (w != 0) {
            fprintf(out, "0x%08llx: %08x\n",
                    (unsigned long long)addr, w);
        }
    }

    
}


// returns true if HALTED, false otherwise
bool execute(CPUState *cpu, DecodedInstruction *d) {
    char bits[33];
    uint32_to_binstr(d->raw, bits);
    switch (d->group) {
        case DP_IMM:
            execute_dp_imm(cpu, d);
            cpu->PC += 4;
            break;
        case DP_REG:
            execute_dp_reg(cpu, d);
            cpu->PC += 4;
            break;
        case LOAD_STORE:
            execute_load_store(cpu, d);
            cpu->PC += 4;
            break;
        case BRANCH:
            if (execute_branch(cpu, d)) {
                break;
            }
            cpu->PC += 4;
            break;


        case HALT:
            return true;
        case UNKNOWN:
        default:
            dump_registers_2(cpu);
            dump_memory_2(cpu);
            fprintf(stderr, "Unhandled instruction at PC=0x%llx, %s\n", (unsigned long long)cpu->PC, bits);
            exit(EXIT_FAILURE);
    }
    return false;
}





static inline uint64_t apply_shift(uint64_t value, ShiftType type, uint8_t amount, uint8_t sf) {
    if (amount == 0) return value;
    switch (type) {
        case SHIFT_LSL:
            return value << amount;
        case SHIFT_LSR:
            return value >> amount;
        case SHIFT_ASR:
            if (sf) return (uint64_t)((int64_t)value >> amount);
            else   return (uint64_t)((int32_t)value >> amount);
        case SHIFT_ROR: {
            uint8_t width = sf ? 64 : 32;
            amount %= width;
            return (value >> amount) | (value << (width - amount));
        }
    }
    return value; // fallback
}

void execute_dp_imm(CPUState *cpu, DecodedInstruction *d) {
    uint64_t op1_full = cpu_get_reg(cpu, d->Rn);
    uint64_t op2_full = (uint64_t)d->imm;
    uint64_t op1, op2;

    if (d->sf == 0) {
        // CHANGED: mask operands to 32 bits when sf == 0
        op1 = (uint32_t)op1_full;          /* CHANGED */
        op2 = (uint32_t)op2_full;          /* CHANGED */
    } else {
        op1 = op1_full;
        op2 = op2_full;
    }

    switch (d->immopc) {
        case OP_ADD:
            if (d->sf) {
                uint64_t res = op1 + op2;
                cpu_set_reg(cpu, d->Rd, res);
            } else {
                uint32_t uop1 = (uint32_t)op1;         /* CHANGED: operate on 32 bits */
                uint32_t uop2 = (uint32_t)op2;         /* CHANGED */
                uint32_t res32 = uop1 + uop2;          /* CHANGED */
                cpu_set_reg(cpu, d->Rd, (uint64_t)res32); /* CHANGED: zero-extend back to 64 */
            }
            break;

        case OP_ADDS:
            if (d->sf) {
                // 64-bit ADDS
                uint64_t res = op1 + op2;
                cpu_set_reg(cpu, d->Rd, res);
                cpu->pstate.N = (res >> 63) & 1;
                cpu->pstate.Z = (res == 0);
                cpu->pstate.C = (res < op1);                 /* unsigned carry-out */
                {
                    bool lhs_neg = (op1 >> 63) & 1;
                    bool rhs_neg = (op2 >> 63) & 1;
                    bool res_neg = cpu->pstate.N;
                    cpu->pstate.V = (lhs_neg == rhs_neg) && (res_neg != lhs_neg);
                }
            } else {
                // 32-bit ADDS (mask to 32 bits everywhere)
                uint32_t uop1 = (uint32_t)op1;                /* CHANGED */
                uint32_t uop2 = (uint32_t)op2;                /* CHANGED */
                uint32_t res32 = uop1 + uop2;                 /* CHANGED */
                cpu_set_reg(cpu, d->Rd, (uint64_t)res32);     /* CHANGED: zero-extend result */

                cpu->pstate.N = (res32 >> 31) & 1;            /* CHANGED: highest bit of 32-bit result */
                cpu->pstate.Z = (res32 == 0);                 /* CHANGED */
                cpu->pstate.C = (res32 < uop1);               /* CHANGED: carry-out from 32-bit */
                {
                    bool lhs_neg = (uop1 >> 31) & 1;           /* CHANGED: sign bit of operand */
                    bool rhs_neg = (uop2 >> 31) & 1;           /* CHANGED */
                    bool res_neg = cpu->pstate.N;             /* CHANGED */
                    cpu->pstate.V = (lhs_neg == rhs_neg) && (res_neg != lhs_neg); /* CHANGED */
                }
            }
            break;

        case OP_SUB:
            if (d->sf) {
                uint64_t res = op1 - op2;
                cpu_set_reg(cpu, d->Rd, res);
            } else {
                // 32-bit SUB (mask to 32 bits)
                uint32_t uop1 = (uint32_t)op1;               /* CHANGED */
                uint32_t uop2 = (uint32_t)op2;               /* CHANGED */
                uint32_t res32 = uop1 - uop2;                /* CHANGED */
                cpu_set_reg(cpu, d->Rd, (uint64_t)res32);    /* CHANGED: zero-extend result */
            }
            break;

        case OP_SUBS:
            if (d->sf) {
                // 64-bit SUBS
                uint64_t res = op1 - op2;
                cpu_set_reg(cpu, d->Rd, res);
                cpu->pstate.N = (res >> 63) & 1;
                cpu->pstate.Z = (res == 0);
                cpu->pstate.C = (op1 >= op2);                /* unsigned no-borrow */
                {
                    bool lhs_neg = (op1 >> 63) & 1;
                    bool rhs_neg = (op2 >> 63) & 1;
                    bool res_neg = cpu->pstate.N;
                    cpu->pstate.V = (lhs_neg != rhs_neg) && (res_neg != lhs_neg);
                }
            } else {
                // 32-bit SUBS (mask to 32 bits)
                uint32_t uop1 = (uint32_t)op1;               /* CHANGED */
                uint32_t uop2 = (uint32_t)op2;               /* CHANGED */
                uint32_t res32 = uop1 - uop2;                /* CHANGED */
                cpu_set_reg(cpu, d->Rd, (uint64_t)res32);    /* CHANGED: zero-extend result */

                cpu->pstate.N = (res32 >> 31) & 1;            /* CHANGED */
                cpu->pstate.Z = (res32 == 0);                 /* CHANGED */
                cpu->pstate.C = (uop1 >= uop2);               /* CHANGED: no-borrow */
                {
                    bool lhs_neg = (uop1 >> 31) & 1;           /* CHANGED */
                    bool rhs_neg = (uop2 >> 31) & 1;           /* CHANGED */
                    bool res_neg = cpu->pstate.N;             /* CHANGED */
                    cpu->pstate.V = (lhs_neg != rhs_neg) && (res_neg != lhs_neg); /* CHANGED */
                }
            }
            break;

        case OP_MOVN:
            if (d->sf) {
                uint64_t val = ~d->imm;
                cpu_set_reg(cpu, d->Rd, val);
            } else {
                uint32_t val32 = ~(uint32_t)d->imm;          /* CHANGED: mask to 32 bits */
                cpu_set_reg(cpu, d->Rd, (uint64_t)val32);     /* CHANGED: zero-extend */
            }
            break;

        case OP_MOVZ:
            if (d->sf) {
                cpu_set_reg(cpu, d->Rd, d->imm);
            } else {
                uint32_t val32 = (uint32_t)d->imm;            /* CHANGED: mask to 32 bits */
                cpu_set_reg(cpu, d->Rd, (uint64_t)val32);      /* CHANGED: zero-extend */
            }
            break;

        case OP_MOVK: {
            uint64_t old_full = cpu_get_reg(cpu, d->Rd);
        
            // (A1) The decoder has already done:   d->imm := (imm16 << (hw*16))
            //       So d->imm sits exactly in the bits that MOVK will overwrite.
            uint64_t shifted_imm = (uint64_t)d->imm;           // already at [hw*16..hw*16+15]
        
            // Build a 64-bit mask (0xFFFF << (hw*16)) that covers exactly those 16 bits:
            uint64_t halfword_mask = ((uint64_t)0xFFFF) << ( (unsigned)d->hw * 16 );
        
            if (d->sf) {
                // 64-bit mode: clear that half-word and OR in the pre-shifted immediate.
                uint64_t result = (old_full & ~halfword_mask) | shifted_imm;
                cpu_set_reg(cpu, d->Rd, result);
            } else {
                // 32-bit mode: do everything in W-reg, then zero-extend
                uint32_t old32    = (uint32_t)old_full;
                uint32_t imm32    = (uint32_t)shifted_imm;           
                uint32_t mask32   = (uint32_t)halfword_mask;
                uint32_t result32 = (old32 & ~mask32) | imm32;
                cpu_set_reg(cpu, d->Rd, (uint64_t)result32);
            }
        
            break;
        }

        default:
            fprintf(stderr,
                    "Unsupported DP-IMM opcode %d at PC=0x%016llx\n",
                    d->immopc,
                    (unsigned long long)cpu->PC);
            exit(EXIT_FAILURE);
    }
}

void execute_dp_reg(CPUState *cpu, DecodedInstruction *d) {
    if (d->sf == 0) {
        // 32‐bit (“W”) variant: mask inputs to 32 bits, operate in 32 bits, then zero‐extend result
        uint32_t wop1    = (uint32_t)cpu_get_reg(cpu, d->Rn_r);
        uint32_t wop2raw = (uint32_t)cpu_get_reg(cpu, d->Rm);
        // apply_shift must also be called in 32‐bit mode when sf == 0
        uint32_t wop2    = (uint32_t)apply_shift((uint64_t)wop2raw,
                                                 d->shift_type,
                                                 d->shift_amount,
                                                 d->sf);
        uint32_t wres    = 0;

        uint32_t product = 0;
        uint32_t ra      = (uint32_t)cpu_get_reg(cpu, d->Ra);

        switch (d->regopc) {
            case ROP_ADD:
                wres = wop1 + wop2;  // wraps modulo 2^32
                break;

            case ROP_ADDS:
                wres = wop1 + wop2;
                cpu->pstate.N = (wres >> 31) & 1;
                cpu->pstate.Z = (wres == 0);
                cpu->pstate.C = ((uint64_t)wop1 + wop2) > 0xFFFFFFFFu;
                {
                    bool lhs = (wop1 >> 31) & 1;
                    bool rhs = (wop2 >> 31) & 1;
                    bool res = (wres >> 31) & 1;
                    cpu->pstate.V = (lhs == rhs) && (res != lhs);
                }
                break;

            case ROP_SUB:
                wres = wop1 - wop2;  // wraps modulo 2^32
                break;

            case ROP_SUBS:
                wres = wop1 - wop2;
                cpu->pstate.N = (wres >> 31) & 1;
                cpu->pstate.Z = (wres == 0);
                cpu->pstate.C = (wop1 >= wop2);
                {
                    bool lhs = (wop1 >> 31) & 1;
                    bool rhs = (wop2 >> 31) & 1;
                    bool res = (wres >> 31) & 1;
                    cpu->pstate.V = (lhs != rhs) && (res != lhs);
                }
                break;

            case ROP_AND:
                wres = wop1 & wop2;
                break;

            case ROP_ANDS:
                wres = wop1 & wop2;
                cpu->pstate.N = (wres >> 31) & 1;
                cpu->pstate.Z = (wres == 0);
                // C unchanged
                break;

            case ROP_ORR:
                wres = wop1 | wop2;
                break;

            case ROP_ORN:
                wres = wop1 | ~wop2;
                break;

            case ROP_EOR:
                wres = wop1 ^ wop2;
                break;

            case ROP_EON:
                wres = wop1 ^ ~wop2;
                break;

            case ROP_BIC:
                wres = wop1 & ~wop2;
                break;

            case ROP_BICS:
                wres = wop1 & ~wop2;
                cpu->pstate.N = (wres >> 31) & 1;
                cpu->pstate.Z = (wres == 0);
                // C unchanged
                break;
                
            case ROP_MADD:
                product = wop1 * wop2raw;
                wres = ra + product;
                cpu_set_reg(cpu, d->Rd_r, wres);
                break;

            case ROP_MSUB:
                
                product = wop1 * wop2raw;
                wres = ra - product;
                cpu_set_reg(cpu, d->Rd_r, wres);
                break;
                
            default:
                fprintf(stderr,
                        "Unsupported 32‐bit DP‐REG opcode %d at PC=0x%016llx\n",
                        d->regopc,
                        (unsigned long long)cpu->PC);
                exit(EXIT_FAILURE);
        }

        // Zero‐extend 32‐bit result into the full 64‐bit register
        cpu_set_reg(cpu, d->Rd_r, (uint64_t)wres);
    }
    else {

        // 64‐bit (“X”) variant: full 64‐bit arithmetic/logic
        uint64_t op1     = cpu_get_reg(cpu, d->Rn_r);
        uint64_t op2raw  = cpu_get_reg(cpu, d->Rm);
        uint64_t op2     = apply_shift(op2raw, d->shift_type, d->shift_amount, d->sf);
        uint64_t result  = 0;

        

        printf("%d", (int) (d->regopc));

        switch (d->regopc) {
            case ROP_ADD:
                printf("Hi");
                result = op1 + op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;

            case ROP_ADDS:
                result = op1 + op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                cpu->pstate.N = (result >> 63) & 1;
                cpu->pstate.Z = (result == 0);
                cpu->pstate.C = (result < op1);
                {
                    bool lhs = (op1 >> 63) & 1;
                    bool rhs = (op2 >> 63) & 1;
                    bool res = (result >> 63) & 1;
                    cpu->pstate.V = (lhs == rhs) && (res != lhs);
                }
                break;

            case ROP_SUB:
                result = op1 - op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;

            case ROP_SUBS:
                result = op1 - op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                cpu->pstate.N = (result >> 63) & 1;
                cpu->pstate.Z = (result == 0);
                cpu->pstate.C = (op1 >= op2);
                {
                    bool lhs = (op1 >> 63) & 1;
                    bool rhs = (op2 >> 63) & 1;
                    bool res = (result >> 63) & 1;
                    cpu->pstate.V = (lhs != rhs) && (res != lhs);
                }
                break;

            case ROP_AND:
                result = op1 & op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;

            case ROP_ANDS:
                result = op1 & op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                cpu->pstate.N = (result >> 63) & 1;
                cpu->pstate.Z = (result == 0);
                // C unchanged
                break;

            case ROP_ORR:
                result = op1 | op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;

            case ROP_ORN:
                result = op1 | ~op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;

            case ROP_EOR:
                result = op1 ^ op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;

            case ROP_EON:
                result = op1 ^ ~op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;

            case ROP_BIC:
                result = op1 & ~op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;

            case ROP_BICS:
                result = op1 & ~op2;
                cpu_set_reg(cpu, d->Rd_r, result);
                cpu->pstate.N = (result >> 63) & 1;
                cpu->pstate.Z = (result == 0);
                break;

            case ROP_MADD: {
                uint64_t ra      = cpu_get_reg(cpu, d->Ra);
                uint64_t product = op1 * op2raw;
                result = ra + product;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;
            }
            case ROP_MSUB: {
                uint64_t ra      = cpu_get_reg(cpu, d->Ra);
                uint64_t product = op1 * op2raw;
                
                result = ra - product;
                cpu_set_reg(cpu, d->Rd_r, result);
                break;
            
            default:
                fprintf(stderr,
                        "Unsupported 64‐bit DP‐REG opcode %d at PC=0x%016llx\n",
                        d->regopc,
                        (unsigned long long)cpu->PC);
                exit(EXIT_FAILURE);
        }
    }
}
}




void execute_load_store(CPUState *cpu, DecodedInstruction *d) {

    uint64_t baddr = cpu_get_reg(cpu, d->SDT_xn);
    uint64_t addr; 
    int64_t offset;
    
    switch(d->adressing_mode) {

        case UNSIGNED_OFFSET:
            offset = d->imm12 * (d->sf ? 8 : 4);
            addr   = baddr + offset;
            break;

        case PRE_INDEXED:
            
            baddr  += d->simm9;
            cpu_set_reg(cpu, d->SDT_xn, baddr);
            addr   = baddr;
            break;

        case POST_INDEXED:
            addr   = baddr;
            baddr  += d->simm9;
            cpu_set_reg(cpu, d->SDT_xn, baddr);
            break;

        case REGISTER_OFFSET:
            offset = cpu_get_reg(cpu, d->xm);
            addr   = baddr + offset;
            break;            

        case LITERAL:

            

          
                offset = d->simm19 * 4;
                addr = cpu->PC + offset;
                d->L = 1;
                break;
        }
        if (d->L) {
            if (d->sf) {
                // 64-bit load
                uint64_t v = mem_read64(cpu, addr);
                cpu_set_reg(cpu, d->Rt, v);
            } else {
                // 32-bit load (zero-extend)
                uint32_t v = mem_read32(cpu, addr);
                cpu_set_reg(cpu, d->Rt, v);
            }
        } else {
            if (d->sf) {
                // 64-bit store
                uint64_t v = cpu_get_reg(cpu, d->Rt);
                mem_write64(cpu, addr, v);
            } else {
                // 32-bit store (low word)
                uint32_t v = cpu_get_reg(cpu, d->Rt) & 0xFFFFFFFF;
                mem_write32(cpu, addr, v);
            }
        }
    
        
}





bool execute_branch(CPUState *cpu, DecodedInstruction *d) {
    switch (d->condition) {
    case AL:
        if (d->branchType == DIRECT) {
            cpu->PC = cpu_get_reg(cpu, d->XnB); return true;
        } else {
            cpu->PC += d->offset; return true;
        } 
    case EQ:
        if (cpu->pstate.Z == 1) {cpu->PC += d->offset; return true;}
        break;
    case NE:
        if (cpu->pstate.Z == 0) {cpu->PC += d->offset; return true;}
        break;
    case GE:
        if (cpu->pstate.N == cpu->pstate.V) {cpu->PC += d->offset; return true;}
        break;
    case LT:
        if (cpu->pstate.N != cpu->pstate.V) {cpu->PC += d->offset; return true;}
        break;
    case GT:
        if (cpu->pstate.Z == 0 && cpu->pstate.N == cpu->pstate.V) {
             cpu->PC += d->offset; return true;
        }
        break;
        
    case LE:
        if (!(cpu->pstate.Z == 0 && cpu->pstate.N == cpu->pstate.V)) {
            cpu->PC += d->offset; return true;
        }
        break;

    default:
        fprintf(stderr, "Unsuported Branch condition %d at PC=0x%016llx\n",
            d->condition, (unsigned long long)cpu->PC);
        exit(EXIT_FAILURE);
    }
    return false;   
}

