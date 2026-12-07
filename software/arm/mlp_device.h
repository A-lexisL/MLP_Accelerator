#ifndef MLP_DEVICE_H
#define MLP_DEVICE_H

#include <stdint.h>

enum {
    MLP_SAMPLES = 64,
    MLP_FEATURES = 7,
    MLP_HIDDEN = 2,
    MLP_INPUT_BYTES = MLP_SAMPLES * MLP_FEATURES
};

typedef struct {
    uintptr_t base_address;
    uint64_t timeout_ticks;
} mlp_device;

// Use the AXI-Lite base address from the exported hardware platform.
void mlp_device_init(mlp_device *device, uintptr_t base_address);

// Weights are neuron-major, with the bias first in each row. Commit once for reuse.
int mlp_device_load_weights(const mlp_device *device,
                            const uint8_t hidden[MLP_HIDDEN][MLP_FEATURES + 1],
                            const uint8_t output[MLP_HIDDEN + 1]);

// Commit one sample-major batch; RUN can reuse it until the next load.
int mlp_device_load_input(const mlp_device *device, const uint8_t *input);

// Execute a committed batch. Returns 0 on success, -1 on timeout, -2 on IP error.
int mlp_device_run(const mlp_device *device);

// Read 64 labels after a successful RUN.
void mlp_device_read_output(const mlp_device *device, uint8_t output[MLP_SAMPLES]);

#endif
