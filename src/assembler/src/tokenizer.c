// src/tokenizer.c
// ─────────────────
// Implements a tokenizer to split a line of assembly code into a sequence of strings (tokens).

#include "tokenizer.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/**
 * @brief Splits a line of text into an array of tokens.
 * This function treats whitespace and commas as delimiters. The caller is responsible
 * for freeing the returned array and its contents by calling free_tokens().
 *
 * @param line The null-terminated string to tokenize.
 * @param out_count A pointer to an integer where the number of found tokens will be stored.
 * @return A dynamically allocated array of dynamically allocated strings. Returns NULL on error.
 */
char **tokenize_line(const char *line, int *out_count) {
    // 1) Pre-process the line. We need a writable copy because strtok_r modifies its input.
    char *copy = strdup(line);
    // To simplify tokenizing, we normalize the line by replacing all commas with spaces.
    // This allows us to split on just whitespace characters later.
    for (char *p = copy; *p; ++p) {
        if (*p == ',') *p = ' ';
    }

    // 2) Tokenize the modified string using whitespace as delimiters.
    int    capacity = 8; // Initial capacity for the tokens array.
    int    count    = 0;
    char **tokens   = malloc(capacity * sizeof(*tokens));
    char  *saveptr; // Used by strtok_r to maintain state between calls.
    char  *tok;

    // Get the first token. Delimiters are space, tab, carriage return, and newline.
    tok = strtok_r(copy, " \t\r\n", &saveptr);
    while (tok) {
        // If the token array is full, double its capacity.
        if (count == capacity) {
            capacity *= 2;
            tokens = realloc(tokens, capacity * sizeof(*tokens));
        }
        // Create a permanent copy of the token and store it in our array.
        // This is necessary because the 'copy' buffer will be freed, but we need the tokens to persist.
        tokens[count++] = strdup(tok);

        // Get the next token from the line.
        tok = strtok_r(NULL, " \t\r\n", &saveptr);
    }
    // The temporary, modified copy of the line is no longer needed.
    free(copy);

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