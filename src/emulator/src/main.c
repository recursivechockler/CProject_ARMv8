#include "loader.h"
#include "decode.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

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

  // checks if they pass a third argument (filename) with string.out format
  if (argc == 3) {
      char *name = argv[2];
      out = fopen(name, "w");
  }
  fprintf(out, "Testing decode on test file.\n");
  fprintf(out, "addr         raw       class   opcode    Rd  Rn  Rm  shift  shamt  Ra\n");
  fprintf(out, "---------------------------------------------------------------------\n");
  for (uint64_t addr = 0; addr + 4 <= file_size; addr += 4) {
      uint32_t instr = mem_read32(&cpu, addr);
      DecodedInstruction d = decode(instr);

      // print only a handful of fields; unused ones will be zero
      fprintf(out,
          "0x%08llx  0x%08x  %-7u  %-7u  %3u  %3u  %3u   %1u     %2u    %2u\n",
          (unsigned long long)addr,
          instr,
          d.opclass,
          d.opcode,
          d.Rd,
          d.Rn,
          d.Rm,
          d.shift_type,
          d.shift_amount,
          d.Ra
      );
  }

  // dump non zero memory
  fprintf(out, "Dumping memory...\n");
  for (uint64_t addr = 0; addr < file_size; addr += 4) {
    uint32_t w = mem_read32(&cpu, addr);
    if (w != 0) {
        fprintf(out, "0x%08llx: 0x%08x\n",
                (unsigned long long)addr, w);
    }
  }

  // if they added a .out file we close it
  if (out != stdout) fclose(out);

  return EXIT_SUCCESS;
}

// put function inside main
// remove logic to handle no .out
// ask chat for decode logic


