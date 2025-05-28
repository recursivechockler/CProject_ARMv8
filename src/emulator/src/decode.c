#include "decode.h"

static inline uint32_t extract_bits(uint32_t raw, int start, int end) {
    int width = end - start;
    uint32_t mask = ((1u << width) - 1u) << start;
    return (raw & mask) >> start;
}


void read_dp_register(uint32_t raw, DecodedInstruction* d) {
    d->Rd = extract_bits(raw, 0, 4);
    d->Rn = extract_bits(raw, 5, 9);
    d->Rm = extract_bits(raw, 16, 20);
    d->sf = extract_bits(raw, 31, 31);

    if (extract_bits(raw, 28, 28) == 0) {
        if (extract_bits(raw, 24, 24) == 1) {

        }
    } else {

    }
}

DecodedInstruction decode(uint32_t raw) {
    DecodedInstruction d = {0};

    // Case: DP (Immediate)
    if (extract_bits(raw, 26, 28) == 4) read_dp_immediate(raw, &d);

    // Case: DP (Register)
    else if (extract_bits(raw, 25, 28) == 5) read_dp_register(raw, &d);
    
    // Case: Single Data Transfer
    else if (extract_bits(raw, 26, 29) == 14) read_single_data_transfer(raw, &d);
    
    // Case: Load Literal
    else if (extract_bits(raw, 26, 29) == 6) read_load_literal(raw, &d);

    // Branch
    else if (extract_bits(raw, 26, 29) == 5) read_branch(raw, &d);

    return d;
}