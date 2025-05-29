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

int main(int argc, char **argv) {
    // standard error checking
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s <binary-file> (optional: <output-file>)", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror("fopen");
        return EXIT_FAILURE;
    }

    // initialising the CPU
    CPUState cpu;
    init_cpu(&cpu);


    // loading the binary file into CPUState memory
    size_t file_size = loader(f, &cpu);
    fclose(f);

    // implement fde cycle

    while (true) {
        // FETCH
        uint32_t raw = mem_read32(&cpu, cpu.PC)

        // DECODE
        DecodedInstruction d = decode(raw)

        // EXECUTE
        execute(&cpu, &d)

        if (d.group != BRANCH && d.group != HALT) { // ask about branch
            cpu.PC += 4
        }
        else if (d.group == HALT) {
            break
        }
    }

    // creates an output file that defaults to terminal
    FILE *out = stdout;

    // checks if they pass a third argument (filename) with string.out format
    if (argc == 3) {
        char *name = argv[2];
        out = fopen(name, "w");
    }

    // dump non zero memory
    fprintf(out, "Dumping memory...\n");
    for (uint64_t addr = 0; addr < file_size; addr += 4) {
        uint32_t w = mem_read32(&cpu, addr);
        if (w != 0) fprintf(out, "0x%08llx: 0x%08x\n", (unsigned long long)addr, w);
    }

    // if they added a .out file we close it
    if (out != stdout) fclose(out);

    return EXIT_SUCCESS;
}


