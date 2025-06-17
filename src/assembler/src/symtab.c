

// src/symtab.c
// ─────────────────
// A simple label→address map. You can use a linked list, or uthash, etc.

#include "symtab.h"
#include <stdlib.h>
#include <string.h>

void symtab_init(SymTab *st) {
    st->entries  = NULL;
    st->count    = 0;
    st->capacity = 0;
}

void symtab_destroy(SymTab *st) {
    for (size_t i = 0; i < st->count; i++) {
        free(st->entries[i].label);
    }
    free(st->entries);
    st->entries = NULL;
    st->count   = 0;
    st->capacity= 0;
}

void symtab_insert(SymTab *st, const char *label, uint32_t addr) {
    // grow
    if (st->count == st->capacity) {
        size_t nc = st->capacity ? st->capacity * 2 : 16;
        st->entries = realloc(st->entries, nc * sizeof(*st->entries));
        st->capacity = nc;
    }
    st->entries[st->count].label = strdup(label);
    st->entries[st->count].addr  = addr;
    st->count++;
}

bool symtab_lookup(const SymTab *st, const char *label, uint32_t *out_addr) {
    for (size_t i = 0; i < st->count; i++) {
        if (strcmp(st->entries[i].label, label) == 0) {
            *out_addr = st->entries[i].addr;
            return true;
        }
    }
    return false;
}