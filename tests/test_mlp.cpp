#include "../compute/mlp.h"

#include <iostream>

int main(){
	const mlp_data_t input_matrix[DATA_SIZE][INPUT_SIZE] = {
#include "X.inc"
	};
	const mlp_data_t csv_weight_matrix1[INPUT_SIZE+1][HIDDEN_SIZE] = {
#include "w_hid.inc"
	};
	const mlp_data_t csv_weight_matrix2[HIDDEN_SIZE+1][OUTPUT_SIZE] = {
#include "w_out.inc"
	};
	const mlp_data_t labels[DATA_SIZE][OUTPUT_SIZE] = {
#include "labels.inc"
	};
	mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1];
	mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1];
	mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE];

	// Transpose CSV weights so each neuron receives a contiguous weight vector.
	for(unsigned i=0;i<INPUT_SIZE+1;++i){
		for(unsigned j=0;j<HIDDEN_SIZE;++j){
			weight_matrix1[j][i]=csv_weight_matrix1[i][j];
		}
	}
	for(unsigned i=0;i<HIDDEN_SIZE+1;++i){
		for(unsigned j=0;j<OUTPUT_SIZE;++j){
			weight_matrix2[j][i]=csv_weight_matrix2[i][j];
		}
	}

	mlp(input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	unsigned failures=0;
	for(unsigned i=0;i<DATA_SIZE;++i){
		unsigned actual=output_matrix[i][0].to_uint();
		unsigned expected=labels[i][0].to_uint();
		if(actual!=expected){
			std::cerr<<"Sample "<<i<<": actual="<<actual
				<<", expected="<<expected<<'\n';
			++failures;
		}
	}
	std::cout<<(failures ? "FAIL" : "PASS")<<": "
		<<DATA_SIZE-failures<<'/'<<DATA_SIZE<<" samples matched labels.csv\n";
	return failures ? 1 : 0;
}
