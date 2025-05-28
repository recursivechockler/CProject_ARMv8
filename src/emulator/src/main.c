#include "loader.h"
#include "main.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>


void output(FILE *out, CPUState *cpu, size_t file_size) {
  for (uint64_t addr = 0; addr < file_size; addr += 4) {
      uint32_t w = mem_read32(cpu, addr);
      if (w != 0) {
          fprintf(out, "0x%08llx: 0x%08x\n",
                  (unsigned long long)addr, w);
      }
    }
  }

int main(int argc, char **argv) {
  // standard error checking
  if (argc < 2 || argc > 3) {
    fprintf(stderr, "Usage: %s <binary-file> (optional: <output-file>)", argv[0]);
    return EXIT_FAILURE;
  }
  FILE *f = fopen(argv[1], "rb");
  if (!f) {
    perror("fopen");
    return EXIT_FAILURE;
  }

  // initialising the CPU
  CPUState cpu;
  init_cpu(&cpu);

  // loading the binary file into CPUState memory
  size_t file_size = loader(f, &cpu);
  fclose(f);
  
  

  // creates an output file that defaults to terminal
  FILE *out = stdout;

  // checks if they pass a third argument (filename)
  if (argc == 3) {
    //  checks if the user added .out to the name and accounts for the two cases
      char *name = argv[2];
      if (strlen(name) < 5 ||
          strcmp(name + strlen(name) - 4, ".out") != 0) {
          char tmp[512];
          snprintf(tmp, sizeof tmp, "%s.out", name);
          name = tmp;
      }
      out = fopen(name, "w");

      // error checking
      if (!out) { perror("fopen output"); return EXIT_FAILURE; }
  }


  // ←——— HERE is where you dump non-zero memory
  output(out, &cpu, file_size);

  // if they added a file we close it
  if (out != stdout) fclose(out);

  
  
  return EXIT_SUCCESS;
}


