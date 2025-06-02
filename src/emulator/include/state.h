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
    uint64_t regs[30];
    uint64_t ZERO; 
    uint64_t PC; 
    PState pstate; 
}   CPUState;

void init_cpu(CPUState *cpu); 

uint8_t  mem_read8 (CPUState *cpu, uint64_t addr); // reads a single byte
void     mem_write8 (CPUState *cpu, uint64_t addr, uint8_t val); // writes a single byte
uint32_t mem_read32(CPUState *cpu, uint64_t addr); // reads 4 bytes
void     mem_write32(CPUState *cpu, uint64_t addr, uint32_t val); // writes 4 bytes
uint64_t mem_read64(CPUState *cpu, uint64_t addr); // 8 bytes
void mem_write64(CPUState *cpu, uint64_t addr, uint64_t val);

uint64_t cpu_get_reg(CPUState *cpu, int idx); 
void     cpu_set_reg(CPUState *cpu, int idx, uint64_t val);

#endif