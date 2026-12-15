#include "../wrapper/mlp_wrapper.h"

#include <iostream>

// Compare a completed batch against its supplied labels.
static unsigned check_labels(const mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE], const mlp_data_t labels[DATA_SIZE][OUTPUT_SIZE]){
	unsigned failures=0;
	for(unsigned i=0;i<DATA_SIZE;++i){
		if(output_matrix[i][0]!=labels[i][0]){
			std::cerr<<"Sample "<<i<<": actual="<<output_matrix[i][0].to_uint()
				<<", expected="<<labels[i][0].to_uint()<<'\n';
			++failures;
		}
	}
	return failures;
}

int main(){
	mlp_data_t input_matrix[DATA_SIZE][INPUT_SIZE] = {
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
	mlp_data_t output_matrix[DATA_SIZE][OUTPUT_SIZE]={};
	for(unsigned i=0;i<INPUT_SIZE+1;++i){
		for(unsigned j=0;j<HIDDEN_SIZE;++j){
			weight_matrix1[j][i]=csv_weight_matrix1[i][j];
		}
	}
	for(unsigned i=0;i<HIDDEN_SIZE+1;++i){
		weight_matrix2[0][i]=csv_weight_matrix2[i][0];
	}

	unsigned status=mlp_wrapper(MLP_GET_STATUS,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=0){
		std::cerr<<"Initial configuration must be invalid\n";
		return 1;
	}
	status=mlp_wrapper(MLP_RUN,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=MLP_ERROR_NOT_READY){
		std::cerr<<"RUN must reject an unconfigured core\n";
		return 1;
	}
	status=mlp_wrapper(MLP_LOAD_WEIGHTS,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=MLP_WEIGHTS_READY){
		std::cerr<<"Unexpected status after loading weights\n";
		return 1;
	}
	status=mlp_wrapper(MLP_RUN,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=(MLP_WEIGHTS_READY|MLP_ERROR_NOT_READY)){
		std::cerr<<"RUN must also require a committed input batch\n";
		return 1;
	}
	status=mlp_wrapper(MLP_LOAD_INPUT,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=(MLP_WEIGHTS_READY|MLP_INPUT_READY)){
		std::cerr<<"Unexpected status after loading input\n";
		return 1;
	}

	// Change transfer windows to confirm RUN uses the committed buffers.
	for(unsigned i=0;i<DATA_SIZE;++i){
		for(unsigned j=0;j<INPUT_SIZE;++j){
			input_matrix[i][j]=0;
		}
	}
	for(unsigned i=0;i<HIDDEN_SIZE;++i){
		for(unsigned j=0;j<INPUT_SIZE+1;++j){
			weight_matrix1[i][j]=0;
		}
	}
	for(unsigned i=0;i<HIDDEN_SIZE+1;++i){
		weight_matrix2[0][i]=0;
	}

	unsigned failures=0;
	const unsigned valid_status=MLP_WEIGHTS_READY|MLP_INPUT_READY|MLP_OUTPUT_VALID;
	for(unsigned batch=0;batch<2;++batch){
		status=mlp_wrapper(MLP_RUN,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
		if(status!=valid_status){
			std::cerr<<"Unexpected status after RUN\n";
			return 1;
		}
		failures+=check_labels(output_matrix,labels);
	}

	// Reload a bias-only model while retaining the previously loaded input.
	weight_matrix2[0][0]=CLASS_THRESHOLD;
	status=mlp_wrapper(MLP_LOAD_WEIGHTS,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=(MLP_WEIGHTS_READY|MLP_INPUT_READY)){
		std::cerr<<"Reloading weights must invalidate old results\n";
		return 1;
	}
	status=mlp_wrapper(MLP_RUN,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=valid_status){
		std::cerr<<"Unexpected status after running the reloaded model\n";
		return 1;
	}
	for(unsigned i=0;i<DATA_SIZE;++i){
		if(output_matrix[i][0]!=1){
			std::cerr<<"Reloaded model mismatch at sample "<<i<<'\n';
			++failures;
		}
	}
	status=mlp_wrapper(MLP_LOAD_INPUT,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=(MLP_WEIGHTS_READY|MLP_INPUT_READY)){
		std::cerr<<"Reloading input must invalidate old results and retain weights\n";
		return 1;
	}
	status=mlp_wrapper(255,input_matrix,weight_matrix1,weight_matrix2,output_matrix);
	if(status!=(MLP_WEIGHTS_READY|MLP_INPUT_READY|MLP_ERROR_COMMAND)){
		std::cerr<<"Invalid command must preserve the loaded configuration\n";
		return 1;
	}
	std::cout<<(failures ? "FAIL" : "PASS")<<": persistent input/weights, repeated inference and weight reload\n";
	return failures ? 1 : 0;
}
