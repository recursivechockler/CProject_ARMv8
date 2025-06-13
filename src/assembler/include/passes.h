
// include/passes.h
// ─────────────────
// Orchestrates the two‐pass assembly process: first collect labels,
// then re‐scan to build IR, resolve labels, encode, and write.

#ifndef PASSES_H
#define PASSES_H

#include "symtab.h"

/**
 * Pass 1: scan the input file for labels and record their addresses.
 *
 * Each non-label line (instruction or .int) advances the address by 4 bytes.
 */
int first_pass(const char *file_in, SymTab *symtab);

/**
 * Pass 2: re-open the source, tokenize+parse each instruction,
 * resolve label operands, encode, and write the output binary.
 */
int second_pass(const char *file_in, const char *file_out, SymTab *symtab);

#endif // PASSES_H
