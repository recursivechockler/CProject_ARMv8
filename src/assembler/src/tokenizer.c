// src/tokenizer.c
// ─────────────────
// Implements a tokenizer to split a line of assembly code into a sequence of strings (tokens).

#include "tokenizer.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

// Helper: skip spaces and commas
static void skip_delimiters(const char **p) {
    while (**p && (isspace(**p) || **p == ',')) (*p)++;
}

// Splits a line into tokens on whitespace *or* commas.
// Groups memory operands like "[x4], #8" or "[x4, #8]!" as single tokens.
char **tokenize_line(const char *line, int *out_count) {
    int capacity = 8, count = 0;
    char **tokens = malloc(capacity * sizeof *tokens);
    const char *p = line;

    while (*p) {
        skip_delimiters(&p);
        if (*p == '\0') break;

        const char *start = p;
        char *token = NULL;

        if (*p == '[') {
            // Start of memory operand
            const char *mem_start = p;
            int brackets = 1;
            p++;  // skip '['

            while (*p && brackets > 0) {
                if (*p == '[') brackets++;
                else if (*p == ']') brackets--;
                p++;
            }

            // Include trailing '!' (pre-indexed)
            if (*p == '!') p++;

            // Include post-index if ", #imm" follows
            const char *after_bracket = p;
            const char *post = after_bracket;
            skip_delimiters(&post);

            if (*post == '#' || (*post && post[0] == '-' && post[1] == '#')) {
                // Extend to include ", #imm"
                while (*p && *p != '\0' && *p != '\n') {
                    if (*p == ',' || isspace(*p)) {
                        const char *test = p + 1;
                        skip_delimiters(&test);
                        if (*test == '#') {
                            p = test;
                            while (*p && !isspace(*p) && *p != ',') p++;
                        }
                        break;
                    }
                    p++;
                }
            }

            int len = p - mem_start;
            token = malloc(len + 1);
            strncpy(token, mem_start, len);
            token[len] = '\0';
        } else {
            // Normal token (not a memory operand)
            while (*p && !isspace(*p) && *p != ',') p++;
            int len = p - start;
            token = malloc(len + 1);
            strncpy(token, start, len);
            token[len] = '\0';
        }

        if (count == capacity) {
            capacity *= 2;
            tokens = realloc(tokens, capacity * sizeof(*tokens));
        }
        tokens[count++] = token;
    }

    // Return the final count and the array of tokens.
    *out_count = count;
    return tokens;
}

/**
 * @brief Frees the memory allocated by tokenize_line.
 * This function must be called to prevent memory leaks.
 *
 * @param tokens The array of token strings to free.
 * @param count The number of tokens in the array.
 */
void free_tokens(char **tokens, int count) {
    if (!tokens) return;
    // 1. First, free each individual token string that was allocated with strdup().
    for (int i = 0; i < count; i++) {
        free(tokens[i]);
    }
    // 2. Finally, free the array that held the pointers to the tokens.
    free(tokens);
}
