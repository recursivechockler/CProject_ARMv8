#ifndef STATE_H
#define STATE_H

#include <stdint.h>
#include <stddef.h>

#define MEM_SIZE (2 * 1024 * 1024)

typedef struct {
    uint8_t N; 
    uint8_t Z; 
    uint8_t C; 
    uint8_t V; 
}   PState;

typedef struct {
    uint8_t mem[MEM_SIZE]; 
    uint64_t regs[31]; 
    uint64_t PC; 
    PState pstate; 
}   CPUState;

void init_cpu(CPUState *cpu); 

uint8_t  mem_read8 (CPUState *cpu, uint64_t addr); 
void     mem_write8 (CPUState *cpu, uint64_t addr, uint8_t val); 
uint32_t mem_read32(CPUState *cpu, uint64_t addr); 
void     mem_write32(CPUState *cpu, uint64_t addr, uint32_t val); 

uint64_t cpu_get_reg(CPUState *cpu, int idx); 
void     cpu_set_reg(CPUState *cpu, int idx, uint64_t val);

#endif