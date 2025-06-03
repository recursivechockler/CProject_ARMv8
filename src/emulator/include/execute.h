#ifndef EXECUTE_H
#define EXECUTE_H

#include <stdbool.h>
#include "state.h"
#include "decode.h"

void execute_dp_imm(CPUState *cpu, DecodedInstruction *d);
void execute_dp_reg(CPUState *cpu, DecodedInstruction *d);
void execute_load_store(CPUState *cpu, DecodedInstruction *d);
bool execute_branch(CPUState *cpu, DecodedInstruction *d);

bool execute(CPUState *cpu, DecodedInstruction *instruction);

#endif