

// src/symtab.c
// ─────────────────
// A simple label→address map. You can use a linked list, or uthash, etc.

#include "symtab.h"
#include <stdlib.h>
#include <string.h>

struct SymTab {
    // TODO: define buckets or array of entries
};

void symtab_init(SymTab *st) {
    // TODO: initialize data structure
}

void symtab_destroy(SymTab *st) {
    // TODO: free all entries
}

void symtab_insert(SymTab *st, const char *label, uint32_t addr) {
    // TODO: copy label string, insert into map with addr
}

bool symtab_lookup(const SymTab *st, const char *label, uint32_t *out_addr) {
    // TODO: if found, *out_addr=addr; return true; else return false
    return false;
}
