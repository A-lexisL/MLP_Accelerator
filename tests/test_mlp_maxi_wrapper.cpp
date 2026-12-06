#include "../wrapper/mlp_maxi_wrapper.h"

#include <iostream>

int main(){
    mlp_data_t input[DATA_SIZE][INPUT_SIZE] = {
#include "X.inc"
    };
    const mlp_data_t csv_weights1[INPUT_SIZE+1][HIDDEN_SIZE] = {
#include "w_hid.inc"
    };
    const mlp_data_t csv_weights2[HIDDEN_SIZE+1][OUTPUT_SIZE] = {
#include "w_out.inc"
    };
    const mlp_data_t labels[DATA_SIZE][OUTPUT_SIZE] = {
#include "labels.inc"
    };
    mlp_data_t weights1[HIDDEN_SIZE][INPUT_SIZE+1];
    mlp_data_t weights2[OUTPUT_SIZE][HIDDEN_SIZE+1];
    mlp_data_t flat_input[DATA_SIZE*INPUT_SIZE];
    mlp_data_t output[DATA_SIZE];
    mlp_data_t reference[DATA_SIZE][OUTPUT_SIZE];

    for(unsigned feature=0; feature<INPUT_SIZE+1; ++feature){
        for(unsigned neuron=0; neuron<HIDDEN_SIZE; ++neuron){
            weights1[neuron][feature]=csv_weights1[feature][neuron];
        }
    }
    for(unsigned feature=0; feature<HIDDEN_SIZE+1; ++feature){
        weights2[0][feature]=csv_weights2[feature][0];
    }
    for(unsigned sample=0; sample<DATA_SIZE; ++sample){
        for(unsigned feature=0; feature<INPUT_SIZE; ++feature){
            flat_input[sample*INPUT_SIZE+feature]=input[sample][feature];
        }
    }
    mlp(input,weights1,weights2,reference);

    unsigned failures=0;
    unsigned status=mlp_maxi_wrapper(MLP_MAXI_GET_STATUS,flat_input,output,DATA_SIZE,weights1,weights2);
    if(status!=0){ ++failures; }
    status=mlp_maxi_wrapper(MLP_MAXI_RUN,flat_input,output,DATA_SIZE,weights1,weights2);
    if(status!=MLP_MAXI_ERROR_NOT_READY){ ++failures; }
    status=mlp_maxi_wrapper(MLP_MAXI_LOAD_WEIGHTS,flat_input,output,DATA_SIZE,weights1,weights2);
    if(status!=MLP_MAXI_WEIGHTS_READY){ ++failures; }

    // Mutate the AXI-Lite transfer windows: RUN must use committed weights.
    mlp_data_t zero_weights1[HIDDEN_SIZE][INPUT_SIZE+1]={};
    mlp_data_t zero_weights2[OUTPUT_SIZE][HIDDEN_SIZE+1]={};
    const unsigned counts[] = {64, 19, 8, 1};
    for(unsigned case_index=0; case_index<4; ++case_index){
        const unsigned count=counts[case_index];
        for(unsigned i=0;i<DATA_SIZE;++i){ output[i]=255; }
        status=mlp_maxi_wrapper(MLP_MAXI_RUN,flat_input,output,count,zero_weights1,zero_weights2);
        if(status!=(MLP_MAXI_WEIGHTS_READY|MLP_MAXI_OUTPUT_VALID)){ ++failures; }
        for(unsigned i=0;i<count;++i){
            if(output[i]!=reference[i][0] || (case_index==0 && output[i]!=labels[i][0])){
                std::cerr << "Mismatch case=" << case_index << " sample=" << i << '\n';
                ++failures;
            }
        }
        for(unsigned i=count;i<DATA_SIZE;++i){
            if(output[i]!=255){
                std::cerr << "Overwrote invalid tail at sample=" << i << '\n';
                ++failures;
            }
        }
    }

    status=mlp_maxi_wrapper(MLP_MAXI_RUN,flat_input,output,0,zero_weights1,zero_weights2);
    if(status!=(MLP_MAXI_WEIGHTS_READY|MLP_MAXI_ERROR_COUNT)){ ++failures; }
    status=mlp_maxi_wrapper(MLP_MAXI_RUN,flat_input,output,DATA_SIZE+1,zero_weights1,zero_weights2);
    if(status!=(MLP_MAXI_WEIGHTS_READY|MLP_MAXI_ERROR_COUNT)){ ++failures; }

    // Reload output weights and verify that the new model persists across RUNs.
    weights2[0][0]=CLASS_THRESHOLD;
    status=mlp_maxi_wrapper(MLP_MAXI_LOAD_WEIGHTS,flat_input,output,DATA_SIZE,weights1,weights2);
    if(status!=MLP_MAXI_WEIGHTS_READY){ ++failures; }
    status=mlp_maxi_wrapper(MLP_MAXI_RUN,flat_input,output,19,zero_weights1,zero_weights2);
    if(status!=(MLP_MAXI_WEIGHTS_READY|MLP_MAXI_OUTPUT_VALID)){ ++failures; }
    for(unsigned i=0;i<19;++i){
        if(output[i]!=1){ ++failures; }
    }
    std::cout << (failures ? "FAIL" : "PASS")
              << ": m_axi ping-pong 64/19/8/1 samples, persistent weights, mismatches="
              << failures << '\n';
    return failures ? 1 : 0;
}
