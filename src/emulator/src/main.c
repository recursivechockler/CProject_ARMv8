#include "../include/loader.h"
#include "../include/execute.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

FILE* open_file(int argc, char **argv) {
    // standard error checking
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s <binary-file> (optional: <output-file>)", argv[0]);
        exit(EXIT_FAILURE);
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    return f;
}

void dump_registers(CPUState *cpu, int argc, char **argv) {
    FILE *out = stdout;
    if (argc == 3) {
        out = fopen(argv[2], "w");
        if (!out) {
            perror("fopen output file");
            exit(EXIT_FAILURE);
        }
    }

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

    if (out != stdout) fclose(out);
}

void dump_memory(CPUState *cpu, int argc, char **argv) {
    FILE *out = stdout;
    if (argc == 3) {
        out = fopen(argv[2], "a");  // append to the same output file
        if (!out) {
            perror("fopen output file");
            exit(EXIT_FAILURE);
        }
    }

    fprintf(out, "Non-zero memory:\n");
    // MEM_SIZE is 2*1024*1024 from state.h
    for (uint64_t addr = 0; addr < MEM_SIZE; addr += 4) {
        uint32_t w = mem_read32(cpu, addr);
        if (w != 0) {
            fprintf(out, "0x%08llx: %08x\n",
                    (unsigned long long)addr, w);
        }
    }

    if (out != stdout) fclose(out);
}

int main(int argc, char **argv) {
    FILE *f = open_file(argc, argv);

    // initialising the CPU
    CPUState cpu;
    init_cpu(&cpu);

    // loading the binary file
    load(f, &cpu);
    
    dump_memory(&cpu, argc, argv);
    // fde cycle
    while (true) {
        // fetch
        uint32_t raw = mem_read32(&cpu, cpu.PC);

        // decode
        DecodedInstruction d = decode(raw);

        // execute
        if (execute(&cpu, &d)) break;

    }

    dump_registers(&cpu, argc, argv);
    dump_memory(&cpu, argc, argv);

    return EXIT_SUCCESS;
}


