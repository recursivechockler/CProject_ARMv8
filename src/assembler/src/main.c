// src/main.c
// ─────────────────
// Entry point for the assembler. This file orchestrates the assembly process by
// initializing data structures, running the two main passes, and handling cleanup.

#include <stdio.h>
#include <stdlib.h>
#include "symtab.h"   // For symbol table management (e.g., labels)
#include "passes.h"   // For the first and second pass functions
#include "parser.h"   // For mnemonic table initialization

/**
 * @brief Main entry point for the ARM64 assembler.
 * @param argc Argument count.
 * @param argv Argument vector. Expects an input assembly file and an output binary file.
 * @return EXIT_SUCCESS on success, EXIT_FAILURE on error.
 */
int main(int argc, char **argv) {
    // Ensure the correct number of command-line arguments are provided.
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input.s> <output.bin>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // --- Initialization ---

    // 1) Create a symbol table to store label addresses and other symbols found during assembly.
    SymTab symtab;
    symtab_init(&symtab);

    // 1.5) Set up the lookup table that maps instruction mnemonics (e.g., "add", "ldr")
    //      to their internal representations for the parser.
    init_mnemonic_table();

    // --- Assembly Passes ---

    // 2) Run the first pass. This pass reads the input file primarily to find all label
    //    definitions and record their memory addresses in the symbol table. No code is generated yet.
    if (first_pass(argv[1], &symtab) != 0) {
        fprintf(stderr, "Error: first_pass failed\n");
        symtab_destroy(&symtab); // Clean up resources before exiting on failure.
        return EXIT_FAILURE;
    }

    // 3) Run the second pass. This pass reads the input file again. Now that all label
    //    addresses are known, it can translate each instruction into machine code (using the encoder)
    //    and write the result to the output file.
    if (second_pass(argv[1], argv[2], &symtab) != 0) {
        fprintf(stderr, "Error: second_pass failed\n");
        symtab_destroy(&symtab); // Clean up resources before exiting on failure.
        return EXIT_FAILURE;
    }

    // --- Cleanup ---

    // 4) Free all memory associated with the symbol table.
    symtab_destroy(&symtab);

    // Exit successfully after both passes complete without errors.
    return EXIT_SUCCESS;
}