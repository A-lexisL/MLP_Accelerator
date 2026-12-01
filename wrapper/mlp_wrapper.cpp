#include "mlp_wrapper.h"

// Copy one complete configuration matrix into its owned buffer.
template<unsigned ROWS, unsigned COLUMNS>
static void mlp_copy_matrix(const mlp_data_t source[ROWS][COLUMNS], mlp_data_t destination[ROWS][COLUMNS]){
	unsigned i,j;
MLP_COPY_MATRIX_OUTER_LOOP:
	for(i=0;i<ROWS;++i){
MLP_COPY_MATRIX_INNER_LOOP:
		for(j=0;j<COLUMNS;++j){
			destination[i][j]=source[i][j];
		}
	}
}

unsigned mlp_wrapper(unsigned command,
		 const mlp_data_t input_matrix[DATA_SIZE][INPUT_SIZE],
		 const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
		 const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1],
		 mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE]){
#pragma HLS INTERFACE s_axilite port=command bundle=control
#pragma HLS INTERFACE s_axilite port=input_matrix bundle=control
#pragma HLS INTERFACE s_axilite port=weight_matrix1 bundle=control
#pragma HLS INTERFACE s_axilite port=weight_matrix2 bundle=control
#pragma HLS INTERFACE s_axilite port=output_matrix bundle=control
#pragma HLS INTERFACE s_axilite port=return bundle=control

	static mlp_data_t stored_input[DATA_SIZE][INPUT_SIZE];
	static mlp_data_t stored_weights1[HIDDEN_SIZE][INPUT_SIZE+1];
	static mlp_data_t stored_weights2[OUTPUT_SIZE][HIDDEN_SIZE+1];
	static bool weights_ready=false;
	static bool input_ready=false;
	static bool output_valid=false;
#pragma HLS RESET variable=weights_ready
#pragma HLS RESET variable=input_ready
#pragma HLS RESET variable=output_valid

	unsigned status=0;
	switch(command){
	case MLP_GET_STATUS:
		break;
	case MLP_LOAD_WEIGHTS:
		mlp_copy_matrix<HIDDEN_SIZE,INPUT_SIZE+1>(weight_matrix1,stored_weights1);
		mlp_copy_matrix<OUTPUT_SIZE,HIDDEN_SIZE+1>(weight_matrix2,stored_weights2);
		weights_ready=true;
		output_valid=false;
		break;
	case MLP_LOAD_INPUT:
		mlp_copy_matrix<DATA_SIZE,INPUT_SIZE>(input_matrix,stored_input);
		input_ready=true;
		output_valid=false;
		break;
	case MLP_RUN:
		if(weights_ready && input_ready){
			mlp(stored_input,stored_weights1,stored_weights2,output_matrix);
			output_valid=true;
		}else{
			status=MLP_ERROR_NOT_READY;
		}
		break;
	default:
		status=MLP_ERROR_COMMAND;
		break;
	}
	status|=weights_ready ? MLP_WEIGHTS_READY : 0;
	status|=input_ready ? MLP_INPUT_READY : 0;
	status|=output_valid ? MLP_OUTPUT_VALID : 0;
	return status;
}
