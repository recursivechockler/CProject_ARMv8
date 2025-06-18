// src/tokenizer.c

#include "tokenizer.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>


// Splits a line into tokens on whitespace *or* commas. 
// Caller must free with free_tokens.
char **tokenize_line(const char *line, int *out_count) {
    // 1) Make a writable copy and turn commas into spaces
    char *copy = strdup(line);
    bool inside_brackets = false;
    for (char *p = copy; *p; ++p) {
        if (*p == '[') inside_brackets = true;
        if (*p == ']') inside_brackets = false;
        if (*p == ',' && !inside_brackets) *p = ' ';
    }


    // 2) Tokenize on whitespace
    int    capacity = 8;
    int    count    = 0;
    char **tokens   = malloc(capacity * sizeof *tokens);
    char  *saveptr, *tok;
    tok = strtok_r(copy, " \t\r\n", &saveptr);
    while (tok) {
        if (count == capacity) {
            capacity *= 2;
            tokens = realloc(tokens, capacity * sizeof *tokens);
        }
        tokens[count++] = strdup(tok);
        tok = strtok_r(NULL, " \t\r\n", &saveptr);
    }
    free(copy);

    *out_count = count;
    return tokens;
}

void free_tokens(char **tokens, int count) {
    for (int i = 0; i < count; i++) {
        free(tokens[i]);
    }
    free(tokens);
}
