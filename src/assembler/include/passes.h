#ifndef PASSES_H
#define PASSES_H

#include "symtab.h"

int first_pass(const char *file_in, SymTab *symtab);
int second_pass(const char *file_in, const char *file_out, SymTab *symtab);

#endif // PASSES_H
