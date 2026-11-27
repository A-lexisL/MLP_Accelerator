#ifndef MLP_H
#define MLP_H
#include <ap_int.h>
using mlp_data_t= ap_uint<8>;
using mlp_product_data_t=ap_uint<16>;
using mlp_accumulator_data_t=ap_uint<19>;

#define DATA_SIZE 64
#define INPUT_SIZE 7
#define HIDDEN_SIZE 2
#define OUTPUT_SIZE 1
#define SIGMOID_SIZE 256
#define CLASS_THRESHOLD 128

// Infer 64 entries with 7 features from unsigned /256 encodings; each weight row starts with bias.
// Hidden lookup inputs saturate at 255; output entries are categorical 0 or 1.
void mlp(const mlp_data_t input_matrix[DATA_SIZE][INPUT_SIZE],
		 const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
		 const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1],
		 mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE]);

#endif // MLP_H
