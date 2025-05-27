#include "binaryloader.h"
#include "state.h"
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

  CPUState cpu;
  init_cpu(&cpu);

  size_t file_size = loader(f, cpu.mem);
  fclose(f);

  size_t n_words = file_size / 4;

  printf("Dumping %zu instructions:\n", n_words);
  for (size_t i = 0; i < n_words; i++) {
      // use your mem_read32 helper for safety
      uint32_t instr = mem_read32(&cpu, i * 4);
      printf("0x%08X\n", instr);
  }


  return EXIT_SUCCESS;
}
