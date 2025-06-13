
// include/symtab.h
// ─────────────────
// A simple symbol table mapping label strings to addresses.

#ifndef SYMTAB_H
#define SYMTAB_H

#include <stdbool.h>
#include <stdint.h>

typedef struct SymTab SymTab;

/**
 * Initialize an empty symbol table.
 */
void symtab_init(SymTab *st);

/**
 * Free all memory used by the symbol table.
 */
void symtab_destroy(SymTab *st);

/**
 * Insert a label→address mapping.
 *
 * @param label  Null-terminated label name.
 * @param addr   Byte address the label points to.
 */
void symtab_insert(SymTab *st, const char *label, uint32_t addr);

/**
 * Look up a label’s address.
 *
 * @return true if found (and *out_addr set), false otherwise.
 */
bool symtab_lookup(const SymTab *st, const char *label, uint32_t *out_addr);

#endif // SYMTAB_H
