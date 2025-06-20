// encoder.h
// ─────────────────
// Public interface for the instruction encoder module.
// The encoder is the final stage of the assembly process, responsible for
// translating the structured Intermediate Representation (IR) of an instruction
// into its corresponding 32-bit binary machine code.
//
// Note: This file has duplicate #include statements. While harmless due to include
// guards, they are redundant.

#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>  // For the uint32_t type, used for the final machine code word.
#include "parser.h" // For the IRInstr type definition, which is the input to the encoder.

// Redundant includes.
#include <stdint.h>
#include "parser.h"

// --- Public API ---

/**
 * @brief Encodes a single Intermediate Representation (IR) instruction into its
 * 32-bit ARM64 machine code equivalent.
 *
 * @param instr A pointer to the constant, fully-parsed IRInstr structure to be encoded.
 * @return The final 32-bit machine code instruction word.
 */
uint32_t encode_ir(const IRInstr *instr);

#endif // ENCODER_H