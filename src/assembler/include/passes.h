// passes.h
// ─────────────────
// Public interface for the core two passes of the assembler.
// This header declares the main functions that orchestrate the assembly process,
// separating the symbol collection phase (first pass) from the code generation
// phase (second pass).

#ifndef PASSES_H
#define PASSES_H

#include "symtab.h" // For the SymTab type definition, which is a critical data
                    // structure passed between the two passes.

/**
 * @brief Performs the first pass of the assembly process.
 * The goal of this pass is to read the input source file, identify all
 * label definitions, and populate the provided symbol table with their
 * corresponding memory addresses.
 *
 * @param file_in The path to the input assembly source file.
 * @param symtab A pointer to an initialized symbol table that will be populated.
 * @return 0 on success, or a non-zero value on failure (e.g., file not found).
 */
int first_pass(const char *file_in, SymTab *symtab);

/**
 * @brief Performs the second pass of the assembly process.
 * This pass re-reads the source file, resolves all label references using the
 * completed symbol table, parses and encodes each instruction, and writes the
 * final machine code to the output file.
 *
 * @param file_in The path to the input assembly source file.
 * @param file_out The path for the final binary output file.
 * @param symtab A pointer to the symbol table that was populated by the first pass.
 * @return 0 on success, or a non-zero value on failure.
 */
int second_pass(const char *file_in, const char *file_out, SymTab *symtab);

#endif // PASSES_H