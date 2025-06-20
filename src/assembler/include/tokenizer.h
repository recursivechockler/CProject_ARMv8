// tokenizer.h
// ─────────────────
// Public interface for the tokenizer utility. The tokenizer is responsible for
// breaking a raw line of assembly source code into a sequence of meaningful
// string tokens, which are then consumed by the parser.

#ifndef TOKENIZER_H // Standard include guard to prevent multiple inclusions
#define TOKENIZER_H // of this header file within the same translation unit.

/**
 * @brief Splits a single line of text into an array of string tokens.
 * This function handles various whitespace and comma delimiters. The memory for
 * the returned array and its contents is dynamically allocated and must be
ared
 * by the caller using the corresponding free_tokens() function.
 *
 * @param line A constant string representing the line of code to be tokenized.
 * @param out_count A pointer to an integer that will be updated with the number of tokens found.
 * @return A dynamically allocated array of dynamically allocated strings (char **).
 */
char **tokenize_line(const char *line, int *out_count);

/**
 * @brief Frees all memory associated with a token array created by tokenize_line().
 * It is crucial to call this function to prevent memory leaks.
 *
 * @param tokens The array of tokens to be freed.
 * @param count The number of tokens in the array, as returned by tokenize_line().
 */
void  free_tokens(char **tokens, int count);

#endif // TOKENIZER_H