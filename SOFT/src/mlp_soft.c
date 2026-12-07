#include "mlp_soft.h"

void mlp_soft_batch(const uint8_t samples[][SOFT_FEATURES], size_t count,
                    const uint8_t hidden_weights[SOFT_FEATURES + 1][SOFT_HIDDEN],
                    const uint8_t output_weights[SOFT_HIDDEN + 1],
                    const uint8_t sigmoid[256], uint32_t encoded_outputs[],
                    uint8_t predicted_labels[])
{
    size_t sample;
    for (sample = 0; sample < count; ++sample) {
        uint8_t hidden[SOFT_HIDDEN];
        unsigned neuron;
        for (neuron = 0; neuron < SOFT_HIDDEN; ++neuron) {
            unsigned feature;
            uint32_t acc = (uint32_t)hidden_weights[0][neuron] * 256U;
            for (feature = 0; feature < SOFT_FEATURES; ++feature) {
                acc += (uint32_t)samples[sample][feature]
                     * (uint32_t)hidden_weights[feature + 1][neuron];
            }
            acc >>= 8;
            /* Match the HLS implementation's lookup endpoint saturation. */
            if (acc > 255U) {
                acc = 255U;
            }
            hidden[neuron] = sigmoid[acc];
        }

        {
            uint32_t acc = (uint32_t)output_weights[0] * 256U;
            for (neuron = 0; neuron < SOFT_HIDDEN; ++neuron) {
                acc += (uint32_t)hidden[neuron]
                     * (uint32_t)output_weights[neuron + 1];
            }
            encoded_outputs[sample] = acc >> 8;
            predicted_labels[sample] = encoded_outputs[sample] >= 128U ? 1U : 0U;
        }
    }
}
