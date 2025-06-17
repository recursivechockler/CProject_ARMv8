


#ifndef WRITER_H
#define WRITER_H

#include <stddef.h>
#include "parser.h"

int write_output(const char *filename, IRInstr **words, size_t count);

#endif // WRITER_H
