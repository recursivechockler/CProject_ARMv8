#ifndef TOKENIZER_H
#define TOKENIZER_H

// Splits a line into tokens. Caller must free with free_tokens.
// Returns a malloc'ed array of malloc'ed strings.
char **tokenize_line(const char *line, int *out_count);
void  free_tokens(char **tokens, int count);

#endif // TOKENIZER_H