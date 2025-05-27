#ifndef LOADER_H
#define LOADER_H

#include "state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Loads the binary in file to cpu->mem
// and returns the size of the file in bytes.
size_t loader(FILE *file, CPUState *cpu);
#endif