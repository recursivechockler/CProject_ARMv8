
// src/tokenizer.c
// ─────────────────
// Splits each line into raw tokens; later post-processing peels off punctuation.

#include "tokenizer.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

char **tokenize_line(const char *line, int *out_count) {
    // TODO:
    // 1) strdup(line) into a mutable buffer
    // 2) use strtok_r(buf, " \t,", &saveptr) to get raw tokens
    // 3) for each raw token:
    //    - peel leading '[' into its own token
    //    - peel trailing ']', ']', ']!','!' into separate tokens
    //    - peel ':' off labels
    // 4) return array via malloc, set *out_count
    *out_count = 0;
    return NULL;
}

void free_tokens(char **tokens, int count) {
    // TODO: for i in [0..count): free(tokens[i]); then free(tokens)
}
