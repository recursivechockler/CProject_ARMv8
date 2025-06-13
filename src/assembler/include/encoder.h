

// include/encoder.h
// ─────────────────
// Packs an IRInstr into its 32-bit AArch64 machine code word.

#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>
#include "parser.h"

/**
 * Given a fully-filled IRInstr, produce its 32-bit encoding.
 *
 * @param instr    The IR node (all labels resolved to immediates).
 * @return         The 32-bit little-endian word to write.
 */
uint32_t encode_ir(const IRInstr *instr);

#endif // ENCODER_H
