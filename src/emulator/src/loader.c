#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "state.h"    // for CPUState and mem_write8
#include "loader.h"

void load(FILE *file, CPUState *cpu) {
    // 1) Seek to end to measure file size
    if (fseek(file, 0, SEEK_END) != 0) {
        perror("fseek");
        exit(EXIT_FAILURE);
    }

    long file_size = ftell(file);
    if (file_size < 0) {
        perror("ftell");
        exit(EXIT_FAILURE);
    }

    // DEBUG: print exactly how many bytes we found on disk
    fprintf(stderr, "[DEBUG] loader: file_size = %ld bytes\n", file_size);

    if ((size_t)file_size > MEM_SIZE) {
        fprintf(stderr,
                "Error: binary too large (%ld bytes), max %d\n",
                file_size, MEM_SIZE);
        exit(EXIT_FAILURE);
    }

    rewind(file);

    // 2) Allocate a temporary buffer to hold the entire file at once
    uint8_t *buf = malloc((size_t)file_size);
    if (!buf) {
        fprintf(stderr, "Error: malloc failed for %ld bytes\n", file_size);
        exit(EXIT_FAILURE);
    }

    // 3) Read everything in one fread call
    size_t nread = fread(buf, 1, (size_t)file_size, file);
    if (nread != (size_t)file_size) {
        fprintf(stderr,
                "Error: fread only returned %zu of %ld bytes\n",
                nread, file_size);
        free(buf);
        exit(EXIT_FAILURE);
    }

    // 4) Copy each byte into the emulated memory
    for (size_t i = 0; i < (size_t)file_size; i++) {
        mem_write8(cpu, i, buf[i]);
    }
    free(buf);

    // 5) Zero‐fill the rest of RAM
    for (size_t i = (size_t)file_size; i < MEM_SIZE; i++) {
        mem_write8(cpu, i, 0);
    }

    fclose(file);
}
