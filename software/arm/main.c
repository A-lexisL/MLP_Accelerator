#include "mlp_device.h"

#include <inttypes.h>
#include <stdio.h>

#include "xparameters.h"
#include "xtime_l.h"

#ifndef MLP_VARIANT
#define MLP_VARIANT "P0"
#endif
#ifndef MLP_REPETITIONS
#define MLP_REPETITIONS 1000
#endif
#if MLP_REPETITIONS < 1
#error MLP_REPETITIONS must be positive
#endif

#ifndef MLP_BASE_ADDRESS
#if defined(XPAR_MLP_WRAPPER_0_S_AXI_CONTROL_BASEADDR)
#define MLP_BASE_ADDRESS XPAR_MLP_WRAPPER_0_S_AXI_CONTROL_BASEADDR
#elif defined(XPAR_XMLP_WRAPPER_0_S_AXI_CONTROL_BASEADDR)
#define MLP_BASE_ADDRESS XPAR_XMLP_WRAPPER_0_S_AXI_CONTROL_BASEADDR
#else
#error Define MLP_BASE_ADDRESS using the mlp_wrapper address in xparameters.h
#endif
#endif

static const uint8_t inputs[MLP_SAMPLES][MLP_FEATURES] = {
#include "X.inc"
};
static const uint8_t csv_hidden[MLP_FEATURES + 1][MLP_HIDDEN] = {
#include "w_hid.inc"
};
static const uint8_t csv_output[MLP_HIDDEN + 1][1] = {
#include "w_out.inc"
};
static const uint8_t labels[MLP_SAMPLES][1] = {
#include "labels.inc"
};

typedef struct {
    uint64_t total;
    uint64_t minimum;
    uint64_t maximum;
} timing_stats;

static void record(timing_stats *stats, uint64_t ticks){
    stats->total += ticks;
    if(ticks < stats->minimum) stats->minimum = ticks;
    if(ticks > stats->maximum) stats->maximum = ticks;
}

static unsigned check_labels(const uint8_t output[MLP_SAMPLES]){
    unsigned errors = 0;
    for(unsigned i = 0; i < MLP_SAMPLES; ++i){
        if(output[i] != labels[i][0]) ++errors;
    }
    return errors;
}

static void print_stats(const char *test, const timing_stats *stats){
    const uint64_t mean_ns = (stats->total / MLP_REPETITIONS) * UINT64_C(1000000000) / COUNTS_PER_SECOND;
    printf("%s,%s,%u,%u,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\r\n",
           MLP_VARIANT, test, (unsigned)MLP_REPETITIONS, (unsigned)MLP_SAMPLES,
           (uint64_t)COUNTS_PER_SECOND, stats->total, stats->minimum, stats->maximum, mean_ns);
}

int main(void){
    mlp_device device;
    uint8_t hidden[MLP_HIDDEN][MLP_FEATURES + 1];
    uint8_t output_weights[MLP_HIDDEN + 1];
    uint8_t output[MLP_SAMPLES];
    XTime start, end;
    timing_stats run = {0, UINT64_MAX, 0};
    timing_stats batch = {0, UINT64_MAX, 0};

    mlp_device_init(&device, MLP_BASE_ADDRESS);
    for(unsigned neuron = 0; neuron < MLP_HIDDEN; ++neuron){
        for(unsigned feature = 0; feature < MLP_FEATURES + 1; ++feature){
            hidden[neuron][feature] = csv_hidden[feature][neuron];
        }
    }
    for(unsigned i = 0; i < MLP_HIDDEN + 1; ++i) output_weights[i] = csv_output[i][0];

    printf("MLP %s base=0x%08" PRIxPTR "\r\n", MLP_VARIANT, device.base_address);
    XTime_GetTime(&start);
    int status = mlp_device_load_weights(&device, hidden, output_weights);
    XTime_GetTime(&end);
    if(status != 0){
        printf("FAIL: load_weights status=%d\r\n", status);
        return 1;
    }
    printf("weight_setup_ticks=%" PRIu64 " timer_hz=%" PRIu64 "\r\n",
           (uint64_t)(end - start), (uint64_t)COUNTS_PER_SECOND);
    status = mlp_device_load_input(&device, (const uint8_t *)inputs);
    if(status != 0){
        printf("FAIL: load_input status=%d\r\n", status);
        return 1;
    }

    // Warm both CPU and accelerator paths before collecting timing samples.
    for(unsigned i = 0; i < 5; ++i){
        status = mlp_device_run(&device);
        if(status != 0){
            printf("FAIL: warmup status=%d\r\n", status);
            return 1;
        }
        mlp_device_read_output(&device, output);
        if(check_labels(output) != 0){
            printf("FAIL: warmup labels\r\n");
            return 1;
        }
    }

    for(unsigned i = 0; i < MLP_REPETITIONS; ++i){
        XTime_GetTime(&start);
        status = mlp_device_run(&device);
        XTime_GetTime(&end);
        if(status != 0){
            printf("FAIL: RUN iteration=%u status=%d\r\n", i, status);
            return 1;
        }
        record(&run, end - start);
        mlp_device_read_output(&device, output);
        if(check_labels(output) != 0){
            printf("FAIL: RUN labels iteration=%u\r\n", i);
            return 1;
        }
    }

    for(unsigned i = 0; i < MLP_REPETITIONS; ++i){
        XTime_GetTime(&start);
        status = mlp_device_load_input(&device, (const uint8_t *)inputs);
        if(status == 0) status = mlp_device_run(&device);
        if(status == 0) mlp_device_read_output(&device, output);
        XTime_GetTime(&end);
        if(status != 0){
            printf("FAIL: batch iteration=%u status=%d\r\n", i, status);
            return 1;
        }
        record(&batch, end - start);
        if(check_labels(output) != 0){
            printf("FAIL: batch labels iteration=%u\r\n", i);
            return 1;
        }
    }

    printf("PASS: 64/64 labels in warmup and all measured batches\r\n");
    printf("variant,test,iterations,batch_samples,timer_hz,total_ticks,min_ticks,max_ticks,mean_ns\r\n");
    print_stats("run_ps_observed", &run);
    print_stats("batch_input_to_output", &batch);
    return 0;
}
