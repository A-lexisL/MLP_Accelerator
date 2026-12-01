#ifndef MLP_WRAPPER_H
#define MLP_WRAPPER_H

#include "../compute/mlp.h"

enum mlp_command_t {
	MLP_GET_STATUS=0,
	MLP_LOAD_WEIGHTS=1,
	MLP_LOAD_INPUT=2,
	MLP_RUN=3
};

enum mlp_status_flag_t {
	MLP_WEIGHTS_READY=1u<<0,
	MLP_INPUT_READY=1u<<1,
	MLP_OUTPUT_VALID=1u<<2,
	MLP_ERROR_NOT_READY=1u<<3,
	MLP_ERROR_COMMAND=1u<<4
};

// Execute one serial command and return the status flags after completion.
// Load commands commit the argument arrays to persistent internal buffers.
// RUN uses those buffers and writes 64 labels; either load invalidates old results.
// Hardware reset clears readiness flags. Use ap_idle/ap_done for command control.
unsigned mlp_wrapper(unsigned command,
		 const mlp_data_t input_matrix[DATA_SIZE][INPUT_SIZE],
		 const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
		 const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1],
		 mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE]);

#endif // MLP_WRAPPER_H
