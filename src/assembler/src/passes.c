// src/passes.c
// ─────────────────
// Implements the two main passes of the assembly process.

#include "passes.h"
#include "tokenizer.h"
#include "symtab.h"
#include "parser.h"
#include "writer.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/**
 * @brief Performs the first pass of the assembly process.
 * The primary goal of this pass is to identify all labels in the source file
 * and record their corresponding memory addresses in the symbol table.
 * No instructions are parsed or encoded in this pass.
 *
 * @param file_in The path to the input assembly source file.
 * @param symtab A pointer to the symbol table to be populated.
 * @return 0 on success, -1 on file error.
 */
int first_pass(const char *file_in, SymTab *symtab) {
    FILE *f = fopen(file_in, "r");
    if (!f) return -1; // Failed to open input file.

    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    uint32_t addr = 0; // The location counter, starting at address 0.

    // Read the input file line by line.
    while ((read = getline(&line, &len, f)) != -1) {
        int cnt;
        char **tok = tokenize_line(line, &cnt);
        if (cnt > 0) {
            char *t0 = tok[0];
            size_t L = strlen(t0);

            // Check if the first token is a label definition (ends with a colon).
            if (t0[L-1] == ':') {
                // It's a label. Strip the colon from the end.
                t0[L-1] = '\0';
                // Insert the label and its current address into the symbol table.
                symtab_insert(symtab, t0, addr);
                // Free tokens and continue to the next line. Note: address is NOT incremented for a label line.
                free_tokens(tok, cnt);
                continue;
            }
            // If it's not a label, it's an instruction that will occupy 4 bytes.
            addr += 4;
        }
        // Clean up the tokens from the current line.
        free_tokens(tok, cnt);
    }
    // Clean up resources.
    free(line);
    fclose(f);
    return 0;
}

/**
 * @brief Performs the second pass of the assembly process.
 * This pass translates the assembly instructions into machine code. It uses the
 * pre-populated symbol table to resolve label references into immediate addresses.
 * The resulting machine code is then written to the output file.
 *
 * @param file_in The path to the input assembly source file.
 * @param file_out The path to the output binary file.
 * @param symtab A pointer to the populated symbol table from the first pass.
 * @return 0 on success, -1 on file error.
 */
int second_pass(const char *file_in, const char *file_out, SymTab *symtab) {
    FILE *f = fopen(file_in, "r");
    if (!f) return -1;

    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    uint32_t addr = 0; // Location counter, re-initialized for the second pass.

    // Create a dynamic list to hold all the parsed instructions (IR) in memory.
    IRInstr **list = NULL;
    size_t count = 0;

    // Read the input file line by line again.
    while ((read = getline(&line, &len, f)) != -1) {
        int cnt;
        char **tok = tokenize_line(line, &cnt);
        if (cnt > 0) {
            char *t0 = tok[0];
            size_t L = strlen(t0);

            // This time, we only process lines that are NOT label definitions.
            if (t0[L-1] != ':') {
                // --- Label Resolution Step ---
                // Before parsing, iterate through tokens to find and replace labels with their addresses.
                for (int i = 0; i < cnt; i++) {
                    // This is a simple heuristic to identify potential labels. It checks that a token
                    // is not obviously a register, immediate, memory operand, or literal.
                    if (tok[i][0] != '#' && tok[i][0] != 'x' && tok[i][0] != 'w' && tok[i][0] != '[' && tok[i][0] != '=') {
                        uint32_t sym_addr;
                        // Look up the token in the symbol table.
                        if (symtab_lookup(symtab, tok[i], &sym_addr)) {
                            // If found, rewrite the token from a label name to an immediate value (e.g., "loop" -> "#4096").
                            char buf[32];
                            snprintf(buf, sizeof(buf), "#%u", sym_addr);
                            free(tok[i]); // Free the old label string.
                            tok[i] = strdup(buf); // Replace with the new immediate string.
                        }
                    }
                }
                // Parse the (now fully resolved) tokens into an intermediate representation.
                IRInstr *ir = parse_ir(tok, cnt, addr);
                // Add the new IR instruction to our list.
                list = realloc(list, sizeof(*list) * (count+1));
                list[count++] = ir;
                // Increment the address for the next instruction.
                addr += 4;
            }
        }
        free_tokens(tok, cnt);
    }
    free(line);
    fclose(f);

    // --- Output Generation ---
    // Now that all instructions are parsed and in memory, write them to the binary output file.
    fprintf(stderr, ">> Writing %zu instructions to %s\n", count, file_out);
    write_output(file_out, list, count);

    // --- Cleanup ---
    // Free all the memory allocated for the IR instructions and the list itself.
    for (size_t i = 0; i < count; i++) free_ir(list[i]);
    free(list);
    return 0;
}