// #include "loader.h"
// #include "decode.h"
// #include <stdio.h>
// #include <stdlib.h>
// #include <stdint.h>

// int main(int argc, char **argv) {
//     // standard error checking
//     if (argc < 2 || argc > 3) {
//         fprintf(stderr, "Usage: %s <binary-file> (optional: <output-file>)", argv[0]);
//         return EXIT_FAILURE;
//     }

//     FILE *f = fopen(argv[1], "rb");
//     if (!f) {
//         perror("fopen");
//         return EXIT_FAILURE;
//     }

//     // initialising the CPU
//     CPUState cpu;
//     init_cpu(&cpu);

//     // loading the binary file into CPUState memory
//     size_t file_size = loader(f, &cpu);
//     fclose(f);

//     // creates an output file that defaults to terminal
//     FILE *out = stdout;

//     // checks if they pass a third argument (filename) with string.out format
//     if (argc == 3) {
//         char *name = argv[2];
//         out = fopen(name, "w");
//     }

//     // dump non zero memory
//     fprintf(out, "Dumping memory...\n");
//     for (uint64_t addr = 0; addr < file_size; addr += 4) {
//         uint32_t w = mem_read32(&cpu, addr);
//         if (w != 0) fprintf(out, "0x%08llx: 0x%08x\n", (unsigned long long)addr, w);
//     }

//     // if they added a .out file we close it
//     if (out != stdout) fclose(out);

//     const char *group_names[] = {
//         "DP_IMM","DP_REG","LOAD_STORE","BRANCH","HALT","UNKNOWN"
//     };
//     const char *imm_names[] = {
//         "ADD","ADDS","SUB","SUBS","MOVN","MOVZ","MOVK"
//     };
//     const char *reg_names[] = {
//         "ADD","ADDS","SUB","SUBS",
//         "AND","ANDS","ORR","ORN","EOR","EON","BIC","BICS",
//         "MADD","MSUB"
//     }; 

//     size_t n = file_size / 4;
//     for (size_t i = 0; i < n; i++) {
//         uint32_t raw = mem_read32(&cpu, i*4);
//         DecodedInstruction d = decode(raw);

//         printf("0x%04zx: 0x%08x  %-10s", i*4, raw, group_names[d.group]);
//         switch (d.group) {
//         case DP_IMM:
//             printf(" %5s sf=%u Rn=%u Rd=%u imm=0x%llx\n",
//             imm_names[d.immopc], d.sf, d.Rn, d.Rd,
//             (unsigned long long)d.imm);
//             break;
//         case DP_REG:
//             printf(" %5s sf=%u Rn=%u Rd=%u Rm=%u st=%u sa=%u\n",
//             reg_names[d.regopc], d.sf, d.Rn_r, d.Rd_r,
//             d.Rm, d.shift_type, d.shift_amount);
//             break;
//         default:
//             printf("\n");
//         }
//     }

//     return EXIT_SUCCESS;
// }


