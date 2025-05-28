#include "decode.h"

static inline uint32_t extract_bits(uint32_t raw, int start, int end) {
    uint32_t mask = ((1u << (end - start + 1)) - 1) << start;
    return (raw & mask) >> start;
}

void read_dp_register(uint32_t raw, DecodedInstruction* d) {
    d->Rd = extract_bits(raw, 0, 4);
    d->Rn = extract_bits(raw, 5, 9);
    d->Rm = extract_bits(raw, 16, 20);
    d->sf = extract_bits(raw, 31, 31);

    if (extract_bits(raw, 28, 28) == 0b0) {
        if (extract_bits(raw, 21, 21)) {}
    }
}

DecodedInstruction decode(uint32_t raw) {
    DecodedInstruction d = {0};

    // Case: DP (Immediate)
    if (extract_bits(raw, 26, 28) == 0b100) read_dp_immediate(raw, &d);

    // Case: DP (Register)
    else if (extract_bits(raw, 25, 28) == 0b101) read_dp_register(raw, &d);
    
    // Case: Single Data Transfer
    else if (extract_bits(raw, 26, 29) == 0b1110) read_single_data_transfer(raw, &d);
    
    // Case: Load Literal
    else if (extract_bits(raw, 26, 29) == 0b0110) read_load_literal(raw, &d);

    // Branch
    else if (extract_bits(raw, 26, 29) == 0b0101) read_branch(raw, &d);

    return d;
};