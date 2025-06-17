

// src/passes.c
// ─────────────────
// Implements first_pass and second_pass as described above.

#include "passes.h"
#include "tokenizer.h"
#include "symtab.h"
#include "parser.h"
#include "writer.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int first_pass(const char *file_in, SymTab *symtab) {
    FILE *f = fopen(file_in, "r");
    if (!f) return -1;
    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    uint32_t addr = 0;

    while ((read = getline(&line, &len, f)) != -1) {
        int cnt;
        char **tok = tokenize_line(line, &cnt);
        if (cnt > 0) {
            char *t0 = tok[0];
            size_t L = strlen(t0);
            if (t0[L-1] == ':') {
                t0[L-1] = '\0';
                symtab_insert(symtab, t0, addr);
                free_tokens(tok, cnt);
                continue;
            }
            addr += 4;
        }
        free_tokens(tok, cnt);
    }
    free(line);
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
