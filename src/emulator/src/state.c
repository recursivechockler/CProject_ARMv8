#include "../include/state.h"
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

// static void check_mem_alignment(uint64_t addr) {
//     if (addr % 4 != 0) {
//         fprintf(stderr, "Unaligned 32-bit address at 0x%016llx\n", (unsigned long long)addr);
//         exit(EXIT_FAILURE);
//     }
// }

uint8_t mem_read8(CPUState *cpu, uint64_t addr) {
    check_mem_bounds(addr, 1);
    return cpu->mem[addr];
}

void mem_write8(CPUState *cpu, uint64_t addr, uint8_t val) {
    check_mem_bounds(addr, 1);
    cpu->mem[addr] = val;
}

uint32_t mem_read32(CPUState *cpu, uint64_t addr) {
    //check_mem_alignment(addr);
    check_mem_bounds(addr, 4);
    uint32_t w = 0;
    w |= (uint32_t)cpu->mem[addr + 0] << 0;
    w |= (uint32_t)cpu->mem[addr + 1] << 8;
    w |= (uint32_t)cpu->mem[addr + 2] << 16;
    w |= (uint32_t)cpu->mem[addr + 3] << 24;
    return w;
}

void mem_write32(CPUState *cpu, uint64_t addr, uint32_t val) {
    //check_mem_alignment(addr);
    check_mem_bounds(addr, 4);
    cpu->mem[addr + 0] = (val >>  0) & 0xFF;
    cpu->mem[addr + 1] = (val >>  8) & 0xFF;
    cpu->mem[addr + 2] = (val >> 16) & 0xFF;
    cpu->mem[addr + 3] = (val >> 24) & 0xFF;
}

/// Read a 64-bit little-endian value from memory
uint64_t mem_read64(CPUState *cpu, uint64_t addr) {
    // Ensure 8-byte alignment and that addr..addr+7 are valid
    //check_mem_alignment(addr);
    check_mem_bounds(addr, 8);

    uint64_t v = 0;
    v |= (uint64_t)cpu->mem[addr + 0] <<  0;
    v |= (uint64_t)cpu->mem[addr + 1] <<  8;
    v |= (uint64_t)cpu->mem[addr + 2] << 16;
    v |= (uint64_t)cpu->mem[addr + 3] << 24;
    v |= (uint64_t)cpu->mem[addr + 4] << 32;
    v |= (uint64_t)cpu->mem[addr + 5] << 40;
    v |= (uint64_t)cpu->mem[addr + 6] << 48;
    v |= (uint64_t)cpu->mem[addr + 7] << 56;
    return v;
}

/// Write a 64-bit little-endian value to memory
void mem_write64(CPUState *cpu, uint64_t addr, uint64_t val) {
    // Ensure 8-byte alignment and that addr..addr+7 are valid
    //check_mem_alignment(addr);
    check_mem_bounds(addr, 8);

    cpu->mem[addr + 0] = (uint8_t)((val >>  0) & 0xFF);
    cpu->mem[addr + 1] = (uint8_t)((val >>  8) & 0xFF);
    cpu->mem[addr + 2] = (uint8_t)((val >> 16) & 0xFF);
    cpu->mem[addr + 3] = (uint8_t)((val >> 24) & 0xFF);
    cpu->mem[addr + 4] = (uint8_t)((val >> 32) & 0xFF);
    cpu->mem[addr + 5] = (uint8_t)((val >> 40) & 0xFF);
    cpu->mem[addr + 6] = (uint8_t)((val >> 48) & 0xFF);
    cpu->mem[addr + 7] = (uint8_t)((val >> 56) & 0xFF);
}


uint64_t cpu_get_reg(CPUState *cpu, int idx) {
    // zero register
    if (idx == 31) {
            return cpu->ZERO;
    }

    if (idx < 0 || idx > 31) {
        fprintf(stderr, "Invalid register index: X%d\n", idx);
        exit(EXIT_FAILURE);
    }
    return cpu->regs[idx];
}

void cpu_set_reg(CPUState *cpu, int idx, uint64_t val) {
    // zero register
    if (idx == 31) {
        return;
    }

    if (idx < 0 || idx > 31) {
        fprintf(stderr, "Invalid register index: X%d\n", idx);
        exit(EXIT_FAILURE);
    }
    cpu->regs[idx] = val;
}

uint32_t cpu_get_reg_32(CPUState *cpu, int idx) {
    // zero register
    if (idx == 31) {
        return cpu->ZERO;
    }


    if (idx < 0 || idx > 31) {
        fprintf(stderr, "Invalid register index: X%d\n", idx);
        exit(EXIT_FAILURE);
    }
    return cpu->regs[idx] & 0xFFFFFFFFu;
}