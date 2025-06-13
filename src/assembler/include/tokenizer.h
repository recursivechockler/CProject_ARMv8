
// include/tokenizer.h
// ────────────────────────
// Breaks an input line into discrete tokens (mnemonics, registers,
// immediates, brackets, commas, labels, etc.) for the parser to consume.

#ifndef TOKENIZER_H
#define TOKENIZER_H

/**
 * Split a source line into tokens.
 *
 * Delimiters: whitespace (space, tab) and comma.
 * After splitting, calling code should peel off '[' , ']', '!', ':' as separate tokens.
 *
 * @param line      The raw input line (null-terminated).
 * @param out_count Receives the number of tokens in the returned array.
 * @return          A malloc’d array of char*; you must call free_tokens on it.
 */
char **tokenize_line(const char *line, int *out_count);

/**
 * Free an array returned by tokenize_line.
 *
 * @param tokens The array of pointers to free.
 * @param count  How many entries in tokens[].
 */
void free_tokens(char **tokens, int count);

#endif // TOKENIZER_H