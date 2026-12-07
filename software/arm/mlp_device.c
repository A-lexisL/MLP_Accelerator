#include "mlp_device.h"
#include "ip/xmlp_wrapper_hw.h"

#include "xil_io.h"
#include "xtime_l.h"

enum {
    COMMAND_LOAD_WEIGHTS = 1,
    COMMAND_LOAD_INPUT = 2,
    COMMAND_RUN = 3,
    WEIGHTS_READY = 1,
    INPUT_READY = 2,
    OUTPUT_VALID = 4,
    ERROR_MASK = 8 | 16,
    AP_START = 1,
    AP_DONE = 2
};

// AXI-Lite array windows pack four 8-bit entries into each 32-bit word.
static void write_bytes(const mlp_device *device, unsigned offset,
                        const uint8_t *data, unsigned count){
    for(unsigned i = 0; i < count; i += 4){
        uint32_t word = 0;
        for(unsigned byte = 0; byte < 4 && i + byte < count; ++byte){
            word |= (uint32_t)data[i + byte] << (byte * 8);
        }
        Xil_Out32(device->base_address + offset + i, word);
    }
}

static int execute(const mlp_device *device, unsigned command, unsigned required){
    XTime start, now;
    unsigned polls = 0;
    const uintptr_t control = device->base_address + XMLP_WRAPPER_CONTROL_ADDR_AP_CTRL;

    // Reading clears a previous ap_done; writing only AP_START disables auto-restart.
    (void)Xil_In32(control);
    Xil_Out32(device->base_address + XMLP_WRAPPER_CONTROL_ADDR_COMMAND_DATA, command);
    XTime_GetTime(&start);
    Xil_Out32(control, AP_START);
    while((Xil_In32(control) & AP_DONE) == 0){
        // Keep timer reads out of the usual short completion path.
        if((++polls & 255u) == 0){
            XTime_GetTime(&now);
            if(now - start >= device->timeout_ticks){
                return -1;
            }
        }
    }
    const uint32_t status = Xil_In32(device->base_address + XMLP_WRAPPER_CONTROL_ADDR_AP_RETURN);
    return (status & ERROR_MASK) != 0 || (status & required) != required ? -2 : 0;
}

void mlp_device_init(mlp_device *device, uintptr_t base_address){
    device->base_address = base_address;
    device->timeout_ticks = COUNTS_PER_SECOND;
}

int mlp_device_load_weights(const mlp_device *device,
                            const uint8_t hidden[MLP_HIDDEN][MLP_FEATURES + 1],
                            const uint8_t output[MLP_HIDDEN + 1]){
    write_bytes(device, XMLP_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE,
                (const uint8_t *)hidden, MLP_HIDDEN * (MLP_FEATURES + 1));
    write_bytes(device, XMLP_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE,
                output, MLP_HIDDEN + 1);
    return execute(device, COMMAND_LOAD_WEIGHTS, WEIGHTS_READY);
}

int mlp_device_load_input(const mlp_device *device, const uint8_t *input){
    write_bytes(device, XMLP_WRAPPER_CONTROL_ADDR_INPUT_MATRIX_BASE, input, MLP_INPUT_BYTES);
    return execute(device, COMMAND_LOAD_INPUT, INPUT_READY);
}

int mlp_device_run(const mlp_device *device){
    return execute(device, COMMAND_RUN, WEIGHTS_READY | INPUT_READY | OUTPUT_VALID);
}

void mlp_device_read_output(const mlp_device *device, uint8_t output[MLP_SAMPLES]){
    for(unsigned i = 0; i < MLP_SAMPLES; i += 4){
        uint32_t word = Xil_In32(device->base_address + XMLP_WRAPPER_CONTROL_ADDR_OUTPUT_MATRIX_BASE + i);
        for(unsigned byte = 0; byte < 4; ++byte){
            output[i + byte] = (uint8_t)(word >> (byte * 8));
        }
    }
}
