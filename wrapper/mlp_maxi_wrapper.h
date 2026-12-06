#ifndef MLP_MAXI_WRAPPER_H
#define MLP_MAXI_WRAPPER_H

#include "../compute/mlp.h"

enum mlp_maxi_command_t {
    MLP_MAXI_GET_STATUS = 0,
    MLP_MAXI_LOAD_WEIGHTS = 1,
    MLP_MAXI_RUN = 3
};

enum mlp_maxi_status_flag_t {
    MLP_MAXI_WEIGHTS_READY = 1u << 0,
    MLP_MAXI_OUTPUT_VALID = 1u << 2,
    MLP_MAXI_ERROR_NOT_READY = 1u << 3,
    MLP_MAXI_ERROR_COMMAND = 1u << 4,
    MLP_MAXI_ERROR_COUNT = 1u << 5
};

// Input is sample-major: input_ddr[sample * INPUT_SIZE + feature].
// Output is one byte per sample. RUN accepts 1..DATA_SIZE samples.
// LOAD_WEIGHTS commits the 2x8 and 1x3 AXI-Lite weight windows once.
unsigned mlp_maxi_wrapper(unsigned command,
                          const mlp_data_t *input_ddr,
                          mlp_data_t *output_ddr,
                          unsigned sample_count,
                          const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
                          const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1]);

#endif // MLP_MAXI_WRAPPER_H
