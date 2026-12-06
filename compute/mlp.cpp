#include "mlp.h"
#include <hls_stream.h>

struct hidden_pair {
	mlp_data_t h0;
	mlp_data_t h1;
};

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

template<unsigned CAPACITY>
static void mlp_1st_layer_2d(const mlp_data_t input_matrix[CAPACITY][INPUT_SIZE], const mlp_data_t weight_matrix[HIDDEN_SIZE][INPUT_SIZE+1], hls::stream<hidden_pair> &hidden_fifo, unsigned valid_sample_count){
#pragma HLS INLINE off
	unsigned i,j;
MLP_1ST_LAYER_2D_OUTER_LOOP:
	for(i=0;i<valid_sample_count;++i){
#pragma HLS PIPELINE II=1
		hidden_pair pair;
MLP_1ST_LAYER_2D_INNER_LOOP:
		for(j=0;j<HIDDEN_SIZE;++j){
#pragma HLS UNROLL
			mlp_accumulator_data_t index = mlp_1st_layer_1d(input_matrix[i],weight_matrix[j]);
			if(index>=SIGMOID_SIZE){
				index=SIGMOID_SIZE-1;
			}
			mlp_data_t activation = SIGMOID_TABLE[index.to_uint()];
			if(j==0) pair.h0=activation;
			else pair.h1=activation;
		}
		hidden_fifo.write(pair);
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


template<unsigned CAPACITY>
static void mlp_2nd_layer_2d(hls::stream<hidden_pair> &hidden_fifo, const mlp_data_t weight_matrix[OUTPUT_SIZE][HIDDEN_SIZE+1], mlp_data_t output_matrix[CAPACITY][OUTPUT_SIZE], unsigned valid_sample_count){
#pragma HLS INLINE off
	unsigned i,j;
MLP_2ND_LAYER_2D_OUTER_LOOP:
	for(i=0;i<valid_sample_count;++i){
#pragma HLS PIPELINE II=1
		hidden_pair pair = hidden_fifo.read();
		mlp_data_t hidden_vector[HIDDEN_SIZE] = {pair.h0, pair.h1};
MLP_2ND_LAYER_2D_INNER_LOOP:
		for(j=0;j<OUTPUT_SIZE;++j){
			mlp_accumulator_data_t output = mlp_2nd_layer_1d(hidden_vector,weight_matrix[j]);
			output_matrix[i][j] = output>=CLASS_THRESHOLD ? 1 : 0;
		}
	}
}

void mlp(const mlp_data_t input_matrix[DATA_SIZE][INPUT_SIZE],
		 const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
		 const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1],
		 mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE]){
#pragma HLS DATAFLOW
	hls::stream<hidden_pair> hidden_fifo;
#pragma HLS STREAM variable=hidden_fifo depth=2
	mlp_1st_layer_2d<DATA_SIZE>(input_matrix,weight_matrix1,hidden_fifo,DATA_SIZE);
	mlp_2nd_layer_2d<DATA_SIZE>(hidden_fifo,weight_matrix2,output_matrix,DATA_SIZE);
}


void mlp_compute_chunk(const mlp_data_t input_chunk[CHUNK_SIZE][INPUT_SIZE],
                       const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
                       const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1],
                       mlp_data_t output_chunk[CHUNK_SIZE][OUTPUT_SIZE],
                       unsigned valid_sample_count){
#pragma HLS DATAFLOW
	hls::stream<hidden_pair> hidden_fifo;
#pragma HLS STREAM variable=hidden_fifo depth=2
	mlp_1st_layer_2d<CHUNK_SIZE>(input_chunk,weight_matrix1,hidden_fifo,valid_sample_count);
	mlp_2nd_layer_2d<CHUNK_SIZE>(hidden_fifo,weight_matrix2,output_chunk,valid_sample_count);
}
