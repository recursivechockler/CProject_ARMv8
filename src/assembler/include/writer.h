

// include/writer.h
// ─────────────────
// Writes the assembled 32-bit words to a binary file.

#ifndef WRITER_H
#define WRITER_H

#include <stdint.h>
#include <stddef.h>

/**
 * Write an array of 32-bit words to `filename` in binary mode.
 *
 * @param filename  Path to output file.
 * @param words     Array of uint32_t words.
 * @param count     Number of words to write.
 * @return          0 on success, -1 on failure.
 */
int write_output(const char *filename, const uint32_t *words, size_t count);

#endif // WRITER_H
