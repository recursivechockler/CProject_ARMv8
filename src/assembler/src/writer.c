// src/writer.c
// ─────────────────
// Implements the function responsible for writing the encoded machine code to the output file.

#include "writer.h"
#include "encoder.h" // For the encode_ir function.
#include <stdio.h>   // For file I/O operations (fopen, fwrite, fclose).

/**
 * @brief Writes a list of Intermediate Representation (IR) instructions to a binary file.
 * This function iterates through each IR instruction, encodes it into its 32-bit
 * machine code representation, and then writes that 32-bit word to the output file.
 *
 * @param filename The path of the binary file to be created.
 * @param words An array of pointers to the IRInstr structures to be encoded and written.
 * @param count The total number of instructions in the 'words' array.
 * @return 0 on success, -1 if the output file could not be opened.
 */
int write_output(const char *filename, IRInstr **words, size_t count) {
    // Open the specified output file in binary write mode ("wb").
    // 'b' is crucial to ensure raw bytes are written without any text-mode translation.
    FILE *f = fopen(filename, "wb");
    if (!f) {
        // If the file cannot be opened, return an error code.
        return -1;
    }

    // Loop through each IR instruction provided in the list.
    for (size_t i = 0; i < count; i++) {
        // 1. Call the encoder to translate the structured IR into a single 32-bit machine code word.
        uint32_t code = encode_ir(words[i]);

        // 2. Write the resulting 32-bit (4-byte) code directly to the binary file.
        fwrite(&code, sizeof(code), 1, f);
    }

    // Close the file handle to ensure all data is flushed to disk and resources are released.
    fclose(f);
    
    // Return 0 to indicate success.
    return 0;
}