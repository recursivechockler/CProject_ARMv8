
#include "tokenizer.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

char **tokenize_line(const char *line, int *out_count) {
    // Duplicate line for strtok_r
    char *copy = strdup(line);
    char *saveptr;
    char *word;
    char **tokens = NULL;
    int count = 0;

    word = strtok_r(copy, " \t\r\n", &saveptr);
    while (word) {
        // Remove trailing comma if present
        size_t len = strlen(word);
        if (len > 0 && word[len-1] == ',') {
            word[len-1] = '\0';
        }
        // Skip empty
        if (*word) {
            tokens = realloc(tokens, sizeof(*tokens) * (count + 1));
            tokens[count++] = strdup(word);
        }
        word = strtok_r(NULL, " \t\r\n", &saveptr);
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