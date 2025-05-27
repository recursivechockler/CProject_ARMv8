#include "binaryloader.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

int main(int argc, char **argv) {
  if (argc < 2 || argc > 3) {
    fprintf(stderr, "Usage: %s <binary-file> (optional: <output-file>)", argv[0]);
    return EXIT_FAILURE;
  }

  FILE *f = fopen(argv[1], "rb");
  if (!f) {
    perror("fopen");
    return EXIT_FAILURE;
  }

  unsigned char *mem = malloc(MEM_SIZE);
  if (!mem) {
    perror("malloc");
    fclose(f);
    return EXIT_FAILURE;
  }

  size_t file_size = loader(f, mem);
  fclose(f);

  size_t n_words = file_size / 4;

  printf("Dumping %zu instructions:\n", n_words);
  for (size_t i = 0; i < n_words; i++) {
    uint32_t word = 
        (uint32_t)mem[4*i + 0] << 0  |
        (uint32_t)mem[4*i + 1] << 8  |
        (uint32_t)mem[4*i + 2] << 16 |
        (uint32_t)mem[4*i + 3] << 24 ;
    printf("0x%08X\n", word);
  }

  return 0;
}
