// symtab.h
// ─────────────────
// Public interface for the Symbol Table Abstract Data Type (ADT).
// The symbol table is a data structure that maps string labels from the assembly
// source code to their corresponding 32-bit memory addresses. It is populated
// during the first pass and used for lookups during the second pass.

#ifndef SYMTAB_H
#define SYMTAB_H

#include <stdint.h>  // For uint32_t, ensuring addresses are a fixed 32-bit size.
#include <stddef.h>  // For size_t, used for counts, capacities, and sizes.
#include <stdbool.h> // For the bool type, used as a return value for lookups.

/**
 * @brief Represents a single entry (a label-address pair) in the symbol table.
 */
typedef struct {
    char    *label; // The symbolic name of the label (e.g., "loop_start").
    uint32_t addr;   // The 32-bit memory address corresponding to the label.
} SymEntry;

/**
 * @brief Represents the main Symbol Table structure.
 * This implementation uses a dynamic array to store the symbol entries.
 */
typedef struct {
    SymEntry *entries;  // Pointer to the dynamically allocated array of entries.
    size_t    count;    // The current number of entries stored in the table.
    size_t    capacity; // The allocated capacity of the 'entries' array.
} SymTab;

/**
 * @brief Initializes a symbol table to a clean, empty state. Must be called before use.
 * @param st A pointer to the SymTab structure to initialize.
 */
void   symtab_init(SymTab *st);

/**
 * @brief Frees all dynamically allocated memory used by a symbol table.
 * @param st A pointer to the SymTab structure to destroy.
 */
void   symtab_destroy(SymTab *st);

/**
 * @brief Inserts a new label and its associated address into the symbol table.
 * @param st A pointer to the SymTab.
 * @param label The label string. The table will create its own copy of this string.
 * @param addr The 32-bit address for this label.
 */
void   symtab_insert(SymTab *st, const char *label, uint32_t addr);

/**
 * @brief Looks up a label in the symbol table to retrieve its address.
 * @param st A pointer to the constant SymTab to search within.
 * @param label The label string to search for.
 * @param out_addr A pointer to a variable where the found address will be stored.
 * @return True if the label was found, false otherwise.
 */
bool   symtab_lookup(const SymTab *st, const char *label, uint32_t *out_addr);

#endif // SYMTAB_H