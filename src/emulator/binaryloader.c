#include "binaryloader.h"
#include "state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

size_t loader(FILE *file, CPUState *cpu) {
    // Seek to end to determine file size
    if (fseek(file, 0, SEEK_END) != 0) {
        perror("fseek");
        exit(EXIT_FAILURE);
    }
    long file_size = ftell(file);
    if (file_size < 0) {
        perror("ftell");
        exit(EXIT_FAILURE);
    }
    if ((size_t)file_size > MEM_SIZE) {
        fprintf(stderr, "Error: binary too large (%ld bytes), max %d\n", file_size, MEM_SIZE);
        exit(EXIT_FAILURE);
    }
    rewind(file);

    // Read byte-by-byte into CPUState memory with bounds checking
    for (size_t i = 0; i < (size_t)file_size; i++) {
        int byte = fgetc(file);
        if (byte == EOF) {
            fprintf(stderr, "Error: unexpected EOF at %zu\n", i);
            exit(EXIT_FAILURE);
        }
        mem_write8(cpu, i, (uint8_t)byte);
    }
    // Zero-fill the rest of memory
    for (size_t i = file_size; i < MEM_SIZE; i++) {
        mem_write8(cpu, i, 0);
    }
    return (size_t)file_size;
}