

// src/writer.c
// ─────────────────
// Dumps an array of 32-bit words to a binary file.

#include "writer.h"
#include <stdio.h>

int write_output(const char *filename, const uint32_t *words, size_t count) {
    FILE *f = fopen(filename, "wb");
    if (!f) return -1;
    size_t written = fwrite(words, sizeof *words, count, f);
    fclose(f);
    return (written == count) ? 0 : -1;
}
