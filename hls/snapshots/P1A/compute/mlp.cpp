#include "mlp.h"

static const mlp_data_t SIGMOID_TABLE[SIGMOID_SIZE] = {
#include "../tests/sigmoid.csv"
};

static mlp_accumulator_data_t mlp_1st_layer_1d(const mlp_data_t input_vector[INPUT_SIZE], const mlp_data_t weight_vector[INPUT_SIZE+1]){
	unsigned i;
	mlp_accumulator_data_t output = mlp_accumulator_data_t(weight_vector[0])<<8;
MLP_1ST_LAYER_1D_LOOP:
	for(i=0;i<INPUT_SIZE;++i){
		mlp_product_data_t temp = input_vector[i]*weight_vector[i+1];
		output+=temp;
	}
	return output>>8;
}

static void mlp_1st_layer_2d(const mlp_data_t input_matrix[DATA_SIZE][INPUT_SIZE], const mlp_data_t weight_matrix[HIDDEN_SIZE][INPUT_SIZE+1], mlp_data_t output_matrix[DATA_SIZE][HIDDEN_SIZE]){
	unsigned i,j;
MLP_1ST_LAYER_2D_OUTER_LOOP:
	for(i=0;i<DATA_SIZE;++i){
MLP_1ST_LAYER_2D_INNER_LOOP:
		for(j=0;j<HIDDEN_SIZE;++j){
#pragma HLS UNROLL
			mlp_accumulator_data_t index = mlp_1st_layer_1d(input_matrix[i],weight_matrix[j]);
			if(index>=SIGMOID_SIZE){
				index=SIGMOID_SIZE-1;
			}
			output_matrix[i][j] = SIGMOID_TABLE[index.to_uint()];
		}
	}
}

static mlp_accumulator_data_t mlp_2nd_layer_1d(const mlp_data_t input_vector[HIDDEN_SIZE], const mlp_data_t weight_vector[HIDDEN_SIZE+1]){
	unsigned i;
	mlp_accumulator_data_t output = mlp_accumulator_data_t(weight_vector[0])<<8;
MLP_2ND_LAYER_1D_LOOP:
	for(i=0;i<HIDDEN_SIZE;++i){
		mlp_product_data_t temp = input_vector[i]*weight_vector[i+1];
		output+=temp;
	}
	return output>>8;
}


static void mlp_2nd_layer_2d(const mlp_data_t input_matrix[DATA_SIZE][HIDDEN_SIZE], const mlp_data_t weight_matrix[OUTPUT_SIZE][HIDDEN_SIZE+1], mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE]){
	unsigned i,j;
MLP_2ND_LAYER_2D_OUTER_LOOP:
	for(i=0;i<DATA_SIZE;++i){
MLP_2ND_LAYER_2D_INNER_LOOP:
		for(j=0;j<OUTPUT_SIZE;++j){
			mlp_accumulator_data_t output = mlp_2nd_layer_1d(input_matrix[i],weight_matrix[j]);
			output_matrix[i][j] = output>=CLASS_THRESHOLD ? 1 : 0;
		}
	}
}

void mlp(const mlp_data_t input_matrix[DATA_SIZE][INPUT_SIZE],
		 const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
		 const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1],
		 mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE]){
	mlp_data_t hidden_matrix[DATA_SIZE][HIDDEN_SIZE];
	mlp_1st_layer_2d(input_matrix,weight_matrix1,hidden_matrix);
	mlp_2nd_layer_2d(hidden_matrix,weight_matrix2,output_matrix);
}
