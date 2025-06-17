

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