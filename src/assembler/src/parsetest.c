#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

// Helper to print IRInstr info for debugging
void print_ir_instr(IRInstr *instr) {
    if (!instr) {
        printf("NULL IRInstr\n");
        return;
    }
    printf("Address: 0x%x\n", instr->address);
    printf("Opcode: %d\n", instr->opcode);
    printf("Cond: %d\n", instr->cond);
    printf("Num operands: %d\n", instr->num_ops);
    for (int i = 0; i < instr->num_ops; i++) {
        Operand *op = &instr->ops[i];
        printf("Operand %d type: %d\n", i, op->type);
        switch (op->type) {
            case OP_TYPE_REG:
                printf("  Register: %s%d\n", op->reg.is_64 ? "x" : "w", op->reg.reg_no);
                break;
            case OP_TYPE_IMM:
                printf("  Immediate: %ld\n", op->imm);
                break;
            case OP_TYPE_LABEL:
                printf("  Label: %s\n", op->label);
                break;
            case OP_TYPE_MEM:
                printf("  Memory mode: %d, base reg: %d, offset: %ld\n",
                       op->mem.mode, op->mem.base_reg, op->mem.offset);
                if (op->mem.mode == AM_REG_OFFSET)
                    printf("  index reg: %d\n", op->mem.index_reg);
                if (op->mem.mode == AM_LITERAL)
                    printf("  label: %s\n", op->mem.label);
                break;
        }
    }
}

int main() {
    init_mnemonic_table();

    // Test 1: Simple add instruction with registers
    char *tokens1[] = {"add", "x0", "x1", "x2"};
    IRInstr *instr1 = parse_ir(tokens1, 4, 0x1000);
    print_ir_instr(instr1);
    free_ir(instr1);

    // Test 2: Conditional branch (b.eq label)
    char *tokens2[] = {"b.eq", "loop_start"};
    IRInstr *instr2 = parse_ir(tokens2, 2, 0x1004);
    print_ir_instr(instr2);
    free_ir(instr2);

    // Test 3: Memory load instruction with unsigned offset
    char *tokens3[] = {"ldr", "x0", "[x1, #16]"};
    IRInstr *instr3 = parse_ir(tokens3, 3, 0x1008);
    print_ir_instr(instr3);
    free_ir(instr3);

    // Test 4: Memory store instruction with pre-index addressing
    char *tokens4[] = {"str", "w2", "[x3, #4]!"};
    IRInstr *instr4 = parse_ir(tokens4, 3, 0x100C);
    print_ir_instr(instr4);
    free_ir(instr4);

    // Test 5: Immediate operand in instruction
    char *tokens5[] = {"mov", "x0", "#0xFF"};
    IRInstr *instr5 = parse_ir(tokens5, 3, 0x1010);
    print_ir_instr(instr5);
    free_ir(instr5);

    // Test 6: Register operand using special register sp
    char *tokens6[] = {"mov", "x0", "sp"};
    IRInstr *instr6 = parse_ir(tokens6, 3, 0x1014);
    print_ir_instr(instr6);
    free_ir(instr6);

    // Test 7: Label operand in branch
    char *tokens7[] = {"b", "some_label"};
    IRInstr *instr7 = parse_ir(tokens7, 2, 0x1018);
    print_ir_instr(instr7);
    free_ir(instr7);

    // Test 8: Literal pool load
    char *tokens8[] = {"ldr", "x0", "=literal_value"};
    IRInstr *instr8 = parse_ir(tokens8, 3, 0x101C);
    print_ir_instr(instr8);
    free_ir(instr8);

    // Test 9: Invalid mnemonic returns NULL
    char *tokens9[] = {"foo", "x0", "x1"};
    IRInstr *instr9 = parse_ir(tokens9, 3, 0x1020);
    if (instr9 == NULL) {
        printf("Correctly handled invalid mnemonic\n");
    } else {
        printf("Failed to handle invalid mnemonic\n");
        free_ir(instr9);
    }

    return 0;
}
