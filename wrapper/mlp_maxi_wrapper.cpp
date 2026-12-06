#include "mlp_maxi_wrapper.h"

// Read one contiguous DDR range into a PL-local feature-banked buffer.
static void load_chunk(const mlp_data_t *input_ddr,
                       unsigned sample_offset,
                       unsigned valid_sample_count,
                       mlp_data_t local_input[CHUNK_SIZE][INPUT_SIZE]){
#pragma HLS INLINE off
    const unsigned valid_elements = valid_sample_count * INPUT_SIZE;
LOAD_CHUNK_LOOP:
    for(unsigned element=0; element<valid_elements; ++element){
#pragma HLS PIPELINE II=1
        local_input[element / INPUT_SIZE][element % INPUT_SIZE] =
            input_ddr[sample_offset * INPUT_SIZE + element];
    }
}

// Keep all MLP arithmetic in compute/mlp.cpp; only write the completed labels.
static void compute_and_store(const mlp_data_t local_input[CHUNK_SIZE][INPUT_SIZE],
                              const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
                              const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1],
                              mlp_data_t *output_ddr,
                              unsigned sample_offset,
                              unsigned valid_sample_count){
#pragma HLS INLINE off
    mlp_data_t local_output[CHUNK_SIZE][OUTPUT_SIZE];
    mlp_compute_chunk(local_input,weight_matrix1,weight_matrix2,
                      local_output,valid_sample_count);
STORE_CHUNK_LOOP:
    for(unsigned i=0; i<valid_sample_count; ++i){
#pragma HLS PIPELINE II=1
        output_ddr[sample_offset+i] = local_output[i][0];
    }
}

// The two tasks touch different local buffers and independent AXI bundles.
// On the final chunk, next_valid is zero: only the compute task does work.
static void overlap_step(const mlp_data_t *input_ddr,
                         mlp_data_t *output_ddr,
                         mlp_data_t load_buffer[CHUNK_SIZE][INPUT_SIZE],
                         const mlp_data_t compute_buffer[CHUNK_SIZE][INPUT_SIZE],
                         const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
                         const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1],
                         unsigned next_offset,
                         unsigned next_valid,
                         unsigned current_offset,
                         unsigned current_valid){
#pragma HLS INLINE off
#pragma HLS DATAFLOW
    load_chunk(input_ddr,next_offset,next_valid,load_buffer);
    compute_and_store(compute_buffer,weight_matrix1,weight_matrix2,
                      output_ddr,current_offset,current_valid);
}

unsigned mlp_maxi_wrapper(unsigned command,
                          const mlp_data_t *input_ddr,
                          mlp_data_t *output_ddr,
                          unsigned sample_count,
                          const mlp_data_t weight_matrix1[HIDDEN_SIZE][INPUT_SIZE+1],
                          const mlp_data_t weight_matrix2[OUTPUT_SIZE][HIDDEN_SIZE+1]){
#pragma HLS INTERFACE m_axi port=input_ddr offset=slave bundle=gmem_in depth=448
#pragma HLS INTERFACE m_axi port=output_ddr offset=slave bundle=gmem_out depth=64
#pragma HLS INTERFACE s_axilite port=input_ddr bundle=control
#pragma HLS INTERFACE s_axilite port=output_ddr bundle=control
#pragma HLS INTERFACE s_axilite port=sample_count bundle=control
#pragma HLS INTERFACE s_axilite port=command bundle=control
#pragma HLS INTERFACE s_axilite port=weight_matrix1 bundle=control
#pragma HLS INTERFACE s_axilite port=weight_matrix2 bundle=control
#pragma HLS INTERFACE s_axilite port=return bundle=control

    static mlp_data_t stored_weights1[HIDDEN_SIZE][INPUT_SIZE+1];
    static mlp_data_t stored_weights2[OUTPUT_SIZE][HIDDEN_SIZE+1];
    static bool weights_ready=false;
    static bool output_valid=false;
#pragma HLS RESET variable=weights_ready
#pragma HLS RESET variable=output_valid

    unsigned error=0;
    switch(command){
    case MLP_MAXI_GET_STATUS:
        break;
    case MLP_MAXI_LOAD_WEIGHTS:
        for(unsigned i=0; i<HIDDEN_SIZE; ++i){
            for(unsigned j=0; j<INPUT_SIZE+1; ++j){
                stored_weights1[i][j]=weight_matrix1[i][j];
            }
        }
        for(unsigned i=0; i<OUTPUT_SIZE; ++i){
            for(unsigned j=0; j<HIDDEN_SIZE+1; ++j){
                stored_weights2[i][j]=weight_matrix2[i][j];
            }
        }
        weights_ready=true;
        output_valid=false;
        break;
    case MLP_MAXI_RUN:
        output_valid=false;
        if(!weights_ready){
            error=MLP_MAXI_ERROR_NOT_READY;
            break;
        }
        if(sample_count==0 || sample_count>DATA_SIZE){
            error=MLP_MAXI_ERROR_COUNT;
            break;
        }
        {
            mlp_data_t buffer_a[CHUNK_SIZE][INPUT_SIZE];
            mlp_data_t buffer_b[CHUNK_SIZE][INPUT_SIZE];
#pragma HLS ARRAY_PARTITION variable=buffer_a complete dim=2
#pragma HLS ARRAY_PARTITION variable=buffer_b complete dim=2

            const unsigned chunk_count = sample_count / CHUNK_SIZE +
                                         (sample_count % CHUNK_SIZE != 0);
            const unsigned first_valid = sample_count < CHUNK_SIZE ?
                                         sample_count : CHUNK_SIZE;
            load_chunk(input_ddr,0,first_valid,buffer_a);
PING_PONG_CHUNKS:
            for(unsigned chunk=0; chunk<chunk_count; ++chunk){
                const unsigned current_offset = chunk * CHUNK_SIZE;
                const unsigned remaining = sample_count-current_offset;
                const unsigned current_valid = remaining < CHUNK_SIZE ?
                                               remaining : CHUNK_SIZE;
                const bool has_next = chunk+1<chunk_count;
                const unsigned next_offset = has_next ? current_offset+CHUNK_SIZE : 0;
                const unsigned next_remaining = has_next ? sample_count-next_offset : 0;
                const unsigned next_valid = next_remaining < CHUNK_SIZE ?
                                            next_remaining : CHUNK_SIZE;
                if((chunk & 1u)==0){
                    overlap_step(input_ddr,output_ddr,buffer_b,buffer_a,
                                 stored_weights1,stored_weights2,
                                 next_offset,next_valid,current_offset,current_valid);
                }else{
                    overlap_step(input_ddr,output_ddr,buffer_a,buffer_b,
                                 stored_weights1,stored_weights2,
                                 next_offset,next_valid,current_offset,current_valid);
                }
            }
        }
        output_valid=true;
        break;
    default:
        error=MLP_MAXI_ERROR_COMMAND;
        break;
    }
    return error |
           (weights_ready ? MLP_MAXI_WEIGHTS_READY : 0) |
           (output_valid ? MLP_MAXI_OUTPUT_VALID : 0);
}
