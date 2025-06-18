// src/symtab.c
// ─────────────────
// Implementation of a simple Symbol Table Abstract Data Type (ADT) using a dynamic array.
// This structure maps string labels to their corresponding 32-bit memory addresses.

#include "symtab.h"
#include <stdlib.h>
#include <string.h>

/**
 * @brief Initializes a Symbol Table to a clean, empty state.
 * This must be called before the symbol table is used.
 * @param st A pointer to the SymTab structure to initialize.
 */
void symtab_init(SymTab *st) {
    st->entries  = NULL; // Start with no allocated memory for entries.
    st->count    = 0;    // No entries yet.
    st->capacity = 0;    // No allocated capacity yet.
}

/**
 * @brief Frees all memory allocated by the Symbol Table.
 * This includes the main entries array and each individual label string.
 * @param st A pointer to the SymTab structure to destroy.
 */
void symtab_destroy(SymTab *st) {
    // 1. Free each label string, which was individually allocated by strdup().
    for (size_t i = 0; i < st->count; i++) {
        free(st->entries[i].label);
    }
    // 2. Free the main array that held all the entries.
    free(st->entries);

    // 3. Reset the struct members to their initial state to prevent use-after-free errors.
    st->entries = NULL;
    st->count   = 0;
    st->capacity= 0;
}

/**
 * @brief Inserts a new label-to-address mapping into the symbol table.
 * The table automatically grows in capacity if it becomes full.
 * @param st A pointer to the SymTab.
 * @param label The label string to insert. A copy of this string will be made.
 * @param addr The 32-bit address associated with the label.
 */
void symtab_insert(SymTab *st, const char *label, uint32_t addr) {
    // If the table is full, expand its capacity.
    if (st->count == st->capacity) {
        // Double the current capacity, or start with 16 if it's empty.
        size_t new_capacity = st->capacity ? st->capacity * 2 : 16;
        st->entries = realloc(st->entries, new_capacity * sizeof(*st->entries));
        st->capacity = new_capacity;
    }
    // Use strdup() to create a heap-allocated copy of the label string.
    // This ensures the symbol table owns the label memory.
    st->entries[st->count].label = strdup(label);
    st->entries[st->count].addr  = addr;
    st->count++; // Increment the number of active entries.
}

/**
 * @brief Looks up a label in the symbol table to find its address.
 * This implementation uses a simple linear search.
 * @param st A pointer to the constant SymTab to search within.
 * @param label The label string to find.
 * @param out_addr A pointer to a uint32_t where the found address will be stored.
 * @return True if the label was found, false otherwise.
 */
bool symtab_lookup(const SymTab *st, const char *label, uint32_t *out_addr) {
    // Perform a linear search (O(n)) through all current entries.
    for (size_t i = 0; i < st->count; i++) {
        // If the label strings match, we found our entry.
        if (strcmp(st->entries[i].label, label) == 0) {
            // Copy the address to the output parameter and return success.
            *out_addr = st->entries[i].addr;
            return true;
        }
    }
    // If the loop completes without a match, the label was not in the table.
    return false;
}