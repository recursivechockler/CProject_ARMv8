#ifndef SYMTAB_H
#define SYMTAB_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    char    *label;
    uint32_t addr;
} SymEntry;

typedef struct {
    SymEntry *entries;
    size_t    count;
    size_t    capacity;
} SymTab;

void   symtab_init(SymTab *st);
void   symtab_destroy(SymTab *st);
void   symtab_insert(SymTab *st, const char *label, uint32_t addr);
bool   symtab_lookup(const SymTab *st, const char *label, uint32_t *out_addr);

#endif // SYMTAB_H