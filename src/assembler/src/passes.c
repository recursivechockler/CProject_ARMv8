

// src/passes.c
// ─────────────────
// Implements first_pass and second_pass as described above.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokenizer.h"
#include "parser.h"
#include "encoder.h"
#include "symtab.h"
#include "writer.h"
#include "passes.h"

/**
 * First pass: open file and record label→address in symtab.
 */
int first_pass(const char *file_in, SymTab *symtab) {
    FILE *f = fopen(file_in, "r");
    if (!f) return -1;

    char   line[512];
    uint32_t address = 0;

    while (fgets(line, sizeof line, f)) {
        // TODO: strip comments and whitespace
        // If line starts with "label:", extract label and symtab_insert(label,address)
        // Else if non-empty, address += 4
    }

    fclose(f);
    return 0;
}

/**
 * Second pass: tokenize, parse to IR, resolve labels, encode, and write.
 */
int second_pass(const char *file_in, const char *file_out, SymTab *symtab) {
    FILE      *f = fopen(file_in, "r");
    if (!f) return -1;

    uint32_t  *words = NULL;
    size_t      cap  = 0, cnt = 0;
    char        line[512];
    uint32_t    address = 0;

    while (fgets(line, sizeof line, f)) {
        // TODO:
        // 1) skip label-only lines
        // 2) tokenize_line(line,&n) → tokens[]
        // 3) IRInstr *ir = parse_ir(tokens,n,address);
        // 4) resolve any OP_TYPE_LABEL in ir->ops via symtab_lookup
        // 5) uint32_t w = encode_ir(ir);
        // 6) append w to words[] (grow cap if needed)
        // 7) free_ir(ir); free_tokens(tokens,n);
        // 8) address += 4
    }

    fclose(f);

    // Write out collected words[]
    int err = write_output(file_out, words, cnt);
    free(words);
    return err;
}
