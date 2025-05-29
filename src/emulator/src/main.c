#include "loader.h"
#include "decode.h"
#include "state.h"
#include "execute.c"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

typedef struct {
    uint32_t instr;
    AdressingMode expected;
    const char *name;
} TestCase;

FILE* open_binary_file(int argc, char **argv) {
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

void dump_memory(CPUState *cpu, size_t file_size, int argc, char **argv) {
    FILE *out = stdout;

    // If a third argument is provided, use it as output file
    if (argc == 3) {
        char *name = argv[2];
        out = fopen(name, "w");
        if (!out) {
            perror("fopen output file");
            exit(EXIT_FAILURE);
        }
    }

    // Dump memory
    fprintf(out, "Dumping memory...\n");
    for (uint64_t addr = 0; addr < file_size; addr += 4) {
        uint32_t w = mem_read32(cpu, addr);
        if (w != 0) {
            fprintf(out, "0x%08llx: 0x%08x\n", (unsigned long long)addr, w);
        }
    }

    // Close file only if it's not stdout
    if (out != stdout) fclose(out);
}

int main(int argc, char **argv) {
    FILE *f = open_binary_file(argc, argv);

    // initialising the CPU
    CPUState cpu;
    init_cpu(&cpu);

    // loading the binary file into CPUState memory
    size_t file_size = loader(f, &cpu);
    fclose(f);

<<<<<<< src/emulator/src/main.c
    // fde cycle

    while (1) {
        // fetch
        uint32_t raw = mem_read32(&cpu, cpu.PC);

        // decode
        DecodedInstruction d = decode(raw);

        // execute
        if (!execute(&cpu, &d)) break;
    }

    dump_memory(&cpu, file_size, argc, argv);

    return EXIT_SUCCESS;
}


