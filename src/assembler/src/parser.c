#include "parser.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <inttypes.h>
#include <ctype.h>

// Mnemonic table entry
typedef struct {
    const char *mnemonic;
    Opcode      opcode;
    int         arity;
} MnemonicEntry;

static MnemonicEntry mnemonic_table[MNEMONIC_TABLE_SIZE];

// djb2 hash
static uint32_t hash_mnemonic(const char *s) {
    uint32_t hash = 5381;
    int c;
    while ((c = *s++)) hash = ((hash << 5) + hash) + c;
    return hash;
}

void init_mnemonic_table(void) {
    struct { const char *m; Opcode op; int ar; } entries[] = {
        {"add", OP_ADD, 3},   {"adds", OP_ADDS, 3},
        {"sub", OP_SUB, 3},   {"subs", OP_SUBS, 3},
        {"and", OP_AND, 3},   {"ands", OP_ANDS, 3},
        {"orr", OP_ORR, 3},   {"eor", OP_EOR, 3},
        {"bic", OP_BIC, 3},   {"bics",OP_BICS,3},
        {"orn", OP_ORN, 3},   {"eon", OP_EON, 3},
        {"cmp", OP_CMP, 2},   {"cmn", OP_CMN, 2},
        {"neg", OP_NEG, 2},   {"negs",OP_NEGS,2},
        {"tst", OP_ANDS,2},   {"mvn", OP_MVN, 2},
        {"mov", OP_MOV, 2},   {"movz",OP_MOVZ,2},
        {"movn",OP_MOVN,2},   {"movk",OP_MOVK,2},
        {"mul", OP_MUL, 3},   {"madd",OP_MADD,4},
        {"msub",OP_MSUB,4},   {"mneg",OP_MNEG,3},
        {"b",   OP_B,   1},   {"br",  OP_BR,  1},
        {"ldr", OP_LDR, 2},   {"str", OP_STR, 2},
        {".int",OP_INT, 1}
    };
    size_t n = sizeof(entries)/sizeof(entries[0]);
    for (size_t i = 0; i < n; i++) {
        uint32_t h = hash_mnemonic(entries[i].m);
        uint32_t idx = h % MNEMONIC_TABLE_SIZE;
        while (mnemonic_table[idx].mnemonic) {
            idx = (idx + 1) % MNEMONIC_TABLE_SIZE;
        }
        mnemonic_table[idx] = (MnemonicEntry){
            .mnemonic = entries[i].m,
            .opcode   = entries[i].op,
            .arity    = entries[i].ar
        };
    }
}

static bool lookup_mnemonic(const char *m, Opcode *out_op, int *out_arity) {
    uint32_t h = hash_mnemonic(m);
    uint32_t idx = h % MNEMONIC_TABLE_SIZE;
    for (int i = 0; i < MNEMONIC_TABLE_SIZE; i++) {
        MnemonicEntry *e = &mnemonic_table[idx];
        if (e->mnemonic && strcmp(e->mnemonic, m) == 0) {
            *out_op    = e->opcode;
            *out_arity = e->arity;
            return true;
        }
        idx = (idx + 1) % MNEMONIC_TABLE_SIZE;
    }
    return false;
}

bool mnemonic_to_opcode(const char *m, Opcode *out_op, CondCode *out_cond, int *out_arity) {
    // conditional branches b.<cond>
    if (strncmp(m, "b.", 2) == 0) {
        *out_op    = OP_B_COND;
        *out_arity = 1;
        const char *c = m + 2;
        if      (!strcmp(c,"eq")) *out_cond = COND_EQ;
        else if (!strcmp(c,"ne")) *out_cond = COND_NE;
        else if (!strcmp(c,"ge")) *out_cond = COND_GE;
        else if (!strcmp(c,"lt")) *out_cond = COND_LT;
        else if (!strcmp(c,"gt")) *out_cond = COND_GT;
        else if (!strcmp(c,"le")) *out_cond = COND_LE;
        else if (!strcmp(c,"al")) *out_cond = COND_AL;
        else return false;
        return true;
    }
    return lookup_mnemonic(m, out_op, out_arity);
}

// Forward
static Operand parse_register(const char *tok);
static Operand parse_immediate(const char *tok);
static Operand parse_label(const char *tok);
static Operand parse_mem_operand(const char *tok);
static Operand parse_operand(const char *tok);

IRInstr *parse_ir(char **tokens, int count, uint32_t address) {
    IRInstr *I = calloc(1, sizeof *I);
    I->address = address;

    // 1) determine opcode, cond, arity
    if (!mnemonic_to_opcode(tokens[0], &I->opcode, &I->cond, (int*)&I->num_ops)) {
        fprintf(stderr, "Unknown mnemonic: %s\n", tokens[0]);
        free(I);
        return NULL;
    }
    
    if (I->opcode == OP_INT && count > 1 && tokens[1][0] != '#') {
        char buf[64];
        snprintf(buf, sizeof buf, "#%s", tokens[1]);
        free(tokens[1]);
        tokens[1] = strdup(buf);
    }

    // 2) parse the fixed number of operands
    for (int i = 0; i < I->num_ops; i++) {
        I->ops[i] = parse_operand(tokens[i + 1]);
    }

    // 3) Optional shift suffix on last operand:
    //    e.g. add x0, x1, #5, lsl #12
    {
    int base_ops = I->num_ops;
    // need at least: mnemonic + base_ops + shift + amount
    if (count >= base_ops + 3) {
        const char *sh      = tokens[base_ops + 1]; // "lsl","lsr","asr","ror"
        const char *amt_tok = tokens[base_ops + 2]; // e.g. "#12" or "#0x1B"
        int amt = 0;
        if (amt_tok[0] == '#') {
            const char *num = amt_tok + 1;
            if (num[0]=='0' && (num[1]=='x'||num[1]=='X')) {
                amt = (int)strtol(num, NULL, 16);
            } else {
                amt = atoi(num);
            }
        }
        if      (strcmp(sh,"lsl")==0) I->ops[base_ops-1].shift = LSL;
        else if (strcmp(sh,"lsr")==0) I->ops[base_ops-1].shift = LSR;
        else if (strcmp(sh,"asr")==0) I->ops[base_ops-1].shift = ASR;
        else if (strcmp(sh,"ror")==0) I->ops[base_ops-1].shift = ROR;
        I->ops[base_ops-1].shift_amt = amt;
    }
}

    return I;
}

void free_ir(IRInstr *instr) {
    for (int i = 0; i < instr->num_ops; i++) {
        Operand *op = &instr->ops[i];
        if (op->type == OP_TYPE_LABEL) free(op->label);
        if (op->type == OP_TYPE_MEM && op->mem.mode == AM_LITERAL) free(op->mem.label);
    }
    free(instr);
}

//=== parse_register ===
static Operand parse_register(const char *tok) {
    Operand op = { .type = OP_TYPE_REG, .shift = SHIFT_NONE, .shift_amt = 0 };
    if (tok[0]=='x' || tok[0]=='w') {
        op.reg.is_64 = (tok[0]=='x');
        if (!strcmp(tok+1,"zr")) op.reg.reg_no = 31;
        else op.reg.reg_no = atoi(tok+1);
    } else if (!strcmp(tok,"sp")) {
        op.reg.is_64 = true;  op.reg.reg_no = 31;
    } else if (!strcmp(tok,"wsp")) {
        op.reg.is_64 = false; op.reg.reg_no = 31;
    }
    return op;
}

//=== parse_immediate ===
static Operand parse_immediate(const char *tok) {
    Operand op = { .type = OP_TYPE_IMM, .shift = SHIFT_NONE, .shift_amt = 0 };
    if (tok[0]=='#') {
        if (strstr(tok,"0x")) sscanf(tok+1, "%lx", (unsigned long*)&op.imm);
        else                    sscanf(tok+1, "%ld", &op.imm);
    }
    return op;
}

//=== parse_label ===
static Operand parse_label(const char *tok) {
    Operand op = { .type = OP_TYPE_LABEL, .shift = SHIFT_NONE, .shift_amt = 0 };
    op.label = strdup(tok);
    return op;
}

//=== parse_mem_operand ===
static Operand parse_mem_operand(const char *tok) {
    printf("parse_mem_operand: tok = '%s'\n", tok);
    Operand op = { .type = OP_TYPE_MEM, .shift = SHIFT_NONE, .shift_amt = 0 };

    if (tok[0] == '=') {
        op.mem.mode  = AM_LITERAL;
        op.mem.label = strdup(tok + 1);
        return op;
    }

    if (tok[0] == '[') {
        int offset = 0;
        char base[16] = {0}, index[16] = {0};

        // First, explicitly check for post-indexed form
        if (strchr(tok, ']') && strchr(tok, ',') && strchr(tok, '#') && strchr(tok, '[') < strchr(tok, ']') && strchr(tok, ']') < strchr(tok, '#')) {
            // Post-indexed: [xN],#imm
            sscanf(tok, "[%15[^]]", base);
            char *hash = strchr(tok, '#');
            if (hash) offset = (int)strtol(hash + 1, NULL, 0);
            op.mem.mode = AM_POST_INDEX;
            printf("→ Detected post-indexed. base='%s', offset=%d\n", base, offset);
        }

        // Pre-indexed: [xN,#imm]!
        else if (strchr(tok, ']') && strchr(tok, '!')) {
            sscanf(tok, "[%15[^,],", base);
            char *hash = strchr(tok, '#');
            if (hash) offset = (int)strtol(hash + 1, NULL, 0);
            op.mem.mode = AM_PRE_INDEX;
            printf("→ Detected pre-indexed. base='%s', offset=%d\n", base, offset);
        }

        // Unsigned offset: [xN,#imm]
        else if (strchr(tok, ',') && strchr(tok, '#')) {
            sscanf(tok, "[%15[^,]", base);
            char *hash = strchr(tok, '#');
            if (hash) offset = (int)strtol(hash + 1, NULL, 0);
            op.mem.mode = AM_UNSIGNED;
            printf("→ Detected unsigned offset. base='%s', offset=%d\n", base, offset);
        }

        // Register offset: [xN,xM]
        else if (strchr(tok, ',') && !strchr(tok, '#')) {
            sscanf(tok, "[%15[^,],%15[^]]]", base, index);
            op.mem.mode = AM_REG_OFFSET;
            printf("→ Detected reg offset. base='%s', index='%s'\n", base, index);
        }

        // Simple base: [xN]
        else {
            sscanf(tok, "[%15[^]]]", base);
            op.mem.mode = AM_UNSIGNED;
            printf("→ Detected simple base. base='%s'\n", base);
        }

        // Register parsing
        Operand r = parse_register(base);
        op.mem.base_reg = r.reg.reg_no;

        if (index[0]) {
            char *index_trimmed = index;
            while (isspace((unsigned char)*index_trimmed)) index_trimmed++;
            Operand idx = parse_register(index_trimmed);
            op.mem.index_reg = idx.reg.reg_no;
        } else {
            op.mem.index_reg = 0;
        }

        op.mem.offset = offset;
        printf("→ Final offset set to %" PRId64 "\n", op.mem.offset);
    }



    return op;
}



// dispatch parse
static Operand parse_operand(const char *tok) {
    if (tok[0] == '#')      return parse_immediate(tok);
    if (tok[0] == '=' || tok[0] == '[') return parse_mem_operand(tok);
    if (tok[0]=='x'||tok[0]=='w'||!strcmp(tok,"sp")||!strcmp(tok,"wsp"))
        return parse_register(tok);
    return parse_label(tok);
}
