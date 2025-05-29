#include "execute.h"
#include <stdio.h>
#include <stdlib.h>

void execute_dp_imm(CPUState *cpu, DecodedInstruction *d) {}
void execute_dp_reg(CPUState *cpu, DecodedInstruction *d) {}
void execute_load_store(CPUState *cpu, DecodedInstruction *d) {}
void execute_branch(CPUState *cpu, DecodedInstruction *d) {}

// returns true if HALTED, false otherwise
bool execute(CPUState *cpu, DecodedInstruction *d) {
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
            execute_branch(cpu, d);
            break;
        case HALT:
            return true;
        case UNKNOWN:
        default:
            fprintf(stderr, "Unhandled instruction at PC=0x%llx\n", (unsigned long long)cpu->PC);
            exit(EXIT_FAILURE);
    }
    return false;
}