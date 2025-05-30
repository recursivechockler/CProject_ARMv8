#ifndef STATE_H
#define STATE_H

#include <stdint.h>
#include <stddef.h>

// Maxmimum addressable memory is 2MB
#define MEM_SIZE (2 * 1024 * 1024)

// PState has 4 flags
typedef struct {
    uint8_t N; // sign bit of the result
    uint8_t Z; // set only when the result is all zero
    uint8_t C; // in addition, set if addition produced carry
    uint8_t V; // set when there is a signed overflow/underflow
}   PState;

typedef struct & 0xFFFFFFFFu{
    uint8_t mem[MEM_SIZE]; // addressable memory
    uint64_t regs[31]; // 31 general registers
    uint64_t PC; // program counter
    PState pstate; // PSTATE
}   CPUState;

void init_cpu(CPUState *cpu); // sets everything to zero in CPU

uint8_t  mem_read8 (CPUState *cpu, uint64_t addr); // reads a single byte
void     mem_write8 (CPUState *cpu, uint64_t addr, uint8_t val); // writes a single byte
uint32_t mem_read32(CPUState *cpu, uint64_t addr); // reads 4 bytes
void     mem_write32(CPUState *cpu, uint64_t addr, uint32_t val); // writes 4 bytes
uint64_t mem_read64(CPUState *cpu, uint64_t addr); // 8 bytes
void mem_write64(CPUState *cpu, uint64_t addr, uint64_t val);

uint64_t cpu_get_reg(CPUState *cpu, int idx); // gets value at general register
void     cpu_set_reg(CPUState *cpu, int idx, uint64_t val); // writes to general register

#endif