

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

int second_pass(const char *file_in, const char *file_out, SymTab *symtab) {
    FILE *f = fopen(file_in, "r");
    if (!f) return -1;
    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    uint32_t addr = 0;

    IRInstr **list = NULL;
    size_t count = 0;

    while ((read = getline(&line, &len, f)) != -1) {
        int cnt;
        char **tok = tokenize_line(line, &cnt);
        if (cnt > 0) {
            char *t0 = tok[0];
            size_t L = strlen(t0);
            if (t0[L-1] != ':') {
                // resolve label operands if any
                for (int i = 0; i < cnt; i++) {
                    if (tok[i][0] != '#' && tok[i][0] != 'x' && tok[i][0] != 'w' && tok[i][0] != '[' && tok[i][0] != '=') {
                        uint32_t sym_addr;
                        if (symtab_lookup(symtab, tok[i], &sym_addr)) {
                            // rewrite token to immediate
                            char buf[32];
                            snprintf(buf, sizeof(buf), "#%u", sym_addr);
                            free(tok[i]);
                            tok[i] = strdup(buf);
                        }
                    }
                }
                IRInstr *ir = parse_ir(tok, cnt, addr);
                list = realloc(list, sizeof(*list) * (count+1));
                list[count++] = ir;
                addr += 4;
            }
        }
        free_tokens(tok, cnt);
    }
    free(line);
    fclose(f);

    // write binary
    fprintf(stderr, ">> Writing %zu instructions to %s\n", count, file_out);
    write_output(file_out, list, count);

    // cleanup
    for (size_t i = 0; i < count; i++) free_ir(list[i]);
    free(list);
    return 0;
}