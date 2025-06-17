
// src/main.c
// ─────────────────
// Entry point: initialize symbol table, run both passes, clean up.

#include <stdio.h>
#include <stdlib.h>
#include "symtab.h"
#include "passes.h"
#include "parser.h"

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input.s> <output.bin>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // 1) Initialize symbol table
    SymTab symtab;
    symtab_init(&symtab);

    // 1.5) Initialize the mnemonic lookup table
    init_mnemonic_table();

    // 2) First pass: collect all labels
    if (first_pass(argv[1], &symtab) != 0) {
        fprintf(stderr, "Error: first_pass failed\n");
        symtab_destroy(&symtab);
        return EXIT_FAILURE;
    }

    // 3) Second pass: build IR, resolve, encode, write
    if (second_pass(argv[1], argv[2], &symtab) != 0) {
        fprintf(stderr, "Error: second_pass failed\n");
        symtab_destroy(&symtab);
        return EXIT_FAILURE;
    }

    // 4) Clean up
    symtab_destroy(&symtab);
    return EXIT_SUCCESS;
}
