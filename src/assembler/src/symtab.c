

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
