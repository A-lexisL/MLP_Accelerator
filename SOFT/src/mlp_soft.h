#ifndef MLP_SOFT_H
#define MLP_SOFT_H

#include <stddef.h>
#include <stdint.h>

#define SOFT_FEATURES 7
#define SOFT_HIDDEN 2

/* All numeric inputs use raw /256 encodings. CSV weights remain 8 by 2. */
void mlp_soft_batch(const uint8_t samples[][SOFT_FEATURES], size_t count,
                    const uint8_t hidden_weights[SOFT_FEATURES + 1][SOFT_HIDDEN],
                    const uint8_t output_weights[SOFT_HIDDEN + 1],
                    const uint8_t sigmoid[256], uint32_t encoded_outputs[],
                    uint8_t predicted_labels[]);

#endif
