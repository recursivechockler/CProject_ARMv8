

#include "writer.h"
#include "encoder.h"
#include <stdio.h>

int write_output(const char *filename, IRInstr **words, size_t count) {
    FILE *f = fopen(filename, "wb");
    if (!f) return -1;
    for (size_t i = 0; i < count; i++) {
        uint32_t code = encode_ir(words[i]);
        fwrite(&code, sizeof(code), 1, f);
    }
    fclose(f);
    return 0;
}