#include "binaryloader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

size_t loader(FILE *file, unsigned char *mem) {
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
        fprintf(stderr,
                "ERROR: binary too large (%ld bytes), max is %d\n",
                (long)file_size, MEM_SIZE
        );
        exit(EXIT_FAILURE);
    }

    rewind(file);
    size_t read_bytes = fread(mem, 1, file_size, file);
    if (read_bytes != (size_t)file_size) {
        perror("fread");
        exit(EXIT_FAILURE);
    }

    size_t remaining = MEM_SIZE - read_bytes;
    memset(((unsigned char*)mem) + read_bytes, 0, remaining);

    return read_bytes;
}