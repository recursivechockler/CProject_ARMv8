#ifndef BINARYLOADER_H
#define BINARYLOADER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEM_SIZE (2 * 1024 * 1024)

size_t loader(FILE *file, unsigned char *mem);
#endif