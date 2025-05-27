#include "state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void init_cpu(CPUState *cpu) {
    memset(cpu, 0, sizeof(CPUState));
    cpu->pstate.Z = 1;
    cpu->PC = 0;
}

static void check_mem_bounds(uint64_t addr, size_t access_size) {
    if (addr + access_size > MEM_SIZE) {
        fprintf(stderr, "Memory access out of bounds at 0x%016llx\n", (unsigned long long)addr);
        exit(EXIT_FAILURE);
    }
}

static void check_mem_alignment(uint64_t addr) {
    if (addr % 4 != 0) {
        fprintf(stderr, "Unaligned 32-bit address at 0x%016llx\n", (unsigned long long)addr);
        exit(EXIT_FAILURE);
    }
}

uint8_t mem_read8(CPUState *cpu, uint64_t addr) {
    check_mem_bounds(addr, 1);
    return cpu->mem[addr];
}

void mem_write8(CPUState *cpu, uint64_t addr, uint8_t val) {
    check_mem_bounds(addr, 1);
    cpu->mem[addr] = val;
}

uint32_t mem_read32(CPUState *cpu, uint64_t addr) {
    check_mem_alignment(addr);
    check_mem_bounds(addr, 4);
    uint32_t w = 0;
    w |= (uint32_t)cpu->mem[addr + 0] << 0;
    w |= (uint32_t)cpu->mem[addr + 1] << 8;
    w |= (uint32_t)cpu->mem[addr + 2] << 16;
    w |= (uint32_t)cpu->mem[addr + 3] << 24;
    return w;
}

void mem_write32(CPUState *cpu, uint64_t addr, uint32_t val) {
    check_mem_alignment(addr);
    check_mem_bounds(addr, 4);
    cpu->mem[addr + 0] = (val >>  0) & 0xFF;
    cpu->mem[addr + 1] = (val >>  8) & 0xFF;
    cpu->mem[addr + 2] = (val >> 16) & 0xFF;
    cpu->mem[addr + 3] = (val >> 24) & 0xFF;
}

uint64_t cpu_get_reg(CPUState *cpu, int idx) {
    if (idx < 0 || idx > 30) {
        fprintf(stderr, "Invalid register index: X%d\n", idx);
        exit(EXIT_FAILURE);
    }
    return cpu->regs[idx];
}

void cpu_set_reg(CPUState *cpu, int idx, uint64_t val) {
    if (idx < 0 || idx > 30) {
        fprintf(stderr, "Invalid register index: X%d\n", idx);
        exit(EXIT_FAILURE);
    }
    cpu->regs[idx] = val;
}