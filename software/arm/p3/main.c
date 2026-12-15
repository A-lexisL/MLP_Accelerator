#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>

#include "xil_cache.h"
#include "xil_printf.h"
#include "xil_io.h"
#include "xparameters.h"
#include "ip/xmlp_maxi_wrapper.h"

#define SAMPLE_COUNT 64U
#define FEATURE_COUNT 7U
#define HIDDEN_COUNT 2U
#define WEIGHT1_WIDTH (FEATURE_COUNT + 1U)
#define WEIGHT2_WIDTH (HIDDEN_COUNT + 1U)
#define WAIT_LIMIT 10000000U

#define CMD_LOAD_WEIGHTS 1U
#define CMD_RUN 3U
#define STATUS_WEIGHTS_READY 1U
#define STATUS_OUTPUT_VALID 4U

#define MLP_VARIANT "P3"

#ifndef MLP_REPETITIONS
#define MLP_REPETITIONS 1000U
#endif

#if MLP_REPETITIONS < 1
#error MLP_REPETITIONS must be positive
#endif

/* ---------- Cortex-A9 Global Timer ---------- */

#if defined(XPAR_GLOBAL_TMR_BASEADDR)
#define BENCH_GT_BASEADDR XPAR_GLOBAL_TMR_BASEADDR
#elif defined(XPAR_PS7_GLOBALTIMER_0_BASEADDR)
#define BENCH_GT_BASEADDR XPAR_PS7_GLOBALTIMER_0_BASEADDR
#else
#error "Cannot find Cortex-A9 global timer base address in xparameters.h"
#endif

#if defined(XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ)
#define BENCH_CPU_HZ XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ
#elif defined(XPAR_CPU_CORE_CLOCK_FREQ_HZ)
#define BENCH_CPU_HZ XPAR_CPU_CORE_CLOCK_FREQ_HZ
#else
#error "Cannot find Cortex-A9 CPU clock frequency in xparameters.h"
#endif

#define BENCH_COUNTS_PER_SECOND (BENCH_CPU_HZ / 2U)

#define GT_COUNTER_LOWER_OFFSET 0x00U
#define GT_COUNTER_UPPER_OFFSET 0x04U
#define GT_CONTROL_OFFSET       0x08U

typedef uint64_t BenchTime;

static void bench_timer_enable(void)
{
    u32 control = Xil_In32(BENCH_GT_BASEADDR + GT_CONTROL_OFFSET);
    Xil_Out32(BENCH_GT_BASEADDR + GT_CONTROL_OFFSET, control | 0x1U);
}

static BenchTime bench_get_time(void)
{
    u32 high1;
    u32 low;
    u32 high2;

    do {
        high1 = Xil_In32(BENCH_GT_BASEADDR + GT_COUNTER_UPPER_OFFSET);
        low   = Xil_In32(BENCH_GT_BASEADDR + GT_COUNTER_LOWER_OFFSET);
        high2 = Xil_In32(BENCH_GT_BASEADDR + GT_COUNTER_UPPER_OFFSET);
    } while (high1 != high2);

    return ((BenchTime)high1 << 32) | (BenchTime)low;
}

/* ---------- Fixed weights / validation labels ---------- */

static const u8 csv_hidden_weights[WEIGHT1_WIDTH][HIDDEN_COUNT] = {
#include "../../../tests/w_hid.inc"
};

static const u8 csv_output_weights[WEIGHT2_WIDTH][1] = {
#include "../../../tests/w_out.inc"
};

static const u8 golden_labels[SAMPLE_COUNT][1] = {
#include "../../../tests/labels.inc"
};

/* ---------- UART input + DDR buffers ---------- */

static u8 received_input[SAMPLE_COUNT][FEATURE_COUNT] __attribute__((aligned(64)));
static u8 input_ddr[SAMPLE_COUNT][FEATURE_COUNT] __attribute__((aligned(64)));
static u8 output_ddr[SAMPLE_COUNT] __attribute__((aligned(64)));

typedef struct {
    uint64_t total;
    uint64_t minimum;
    uint64_t maximum;
} timing_stats;

static int buffer_is_in_ddr(const void *buffer, u32 length)
{
    UINTPTR first = (UINTPTR)buffer;
    UINTPTR last = first + (UINTPTR)length - 1U;

    return first >= XPAR_PS7_DDR_0_BASEADDRESS &&
           last <= XPAR_PS7_DDR_0_HIGHADDRESS &&
           last >= first;
}

static void uart_discard_to_eol(void)
{
    for (;;) {
        char c = inbyte();
        if (c == '\r' || c == '\n') return;
    }
}

static int uart_confirm_load(void)
{
    xil_printf("Load serial dataset now? [y/N]: ");

    for (;;) {
        char c = inbyte();

        if (c == 'y' || c == 'Y') {
            xil_printf("y\r\n");
            uart_discard_to_eol();
            return 1;
        }

        if (c == 'n' || c == 'N' || c == '\r' || c == '\n') {
            xil_printf("n\r\n");
            return 0;
        }
    }
}

static int uart_read_u8(u8 *value)
{
    unsigned parsed = 0U;
    int have_digit = 0;

    for (;;) {
        char c = inbyte();

        if (c >= '0' && c <= '9') {
            have_digit = 1;
            parsed = parsed * 10U + (unsigned)(c - '0');
            if (parsed > 255U) return -1;
        } else if (have_digit) {
            *value = (u8)parsed;
            return 0;
        }
    }
}

static int receive_dataset_from_uart(void)
{
    xil_printf("\r\nP3 UART INPUT READY\r\n");
    xil_printf("Expected: 64 samples x 7 features = 448 values.\r\n");
    xil_printf("Format: unsigned decimal 0..255; comma/space/newline separated.\r\n");
    xil_printf("INPUT_BEGIN\r\n");

    if (!uart_confirm_load()) {
        xil_printf("INPUT_CANCELLED\r\n");
        return -1;
    }

    xil_printf("Loading serial dataset...\r\n");

    for (u32 sample = 0U; sample < SAMPLE_COUNT; ++sample) {
        for (u32 feature = 0U; feature < FEATURE_COUNT; ++feature) {
            if (uart_read_u8(&received_input[sample][feature]) != 0) {
                xil_printf("INPUT ERROR at sample=%d feature=%d\r\n",
                           (int)sample, (int)feature);
                return -1;
            }
        }

        if ((sample + 1U) % 8U == 0U || sample + 1U == SAMPLE_COUNT) {
            xil_printf("RX_PROGRESS %d/64 samples (%d%%)\r\n",
                       (int)(sample + 1U),
                       (int)(((sample + 1U) * 100U) / SAMPLE_COUNT));
        }
    }

    xil_printf("INPUT_RECEIVED values=448\r\n");
    return 0;
}

static void copy_received_input_to_ddr(void)
{
    for (u32 sample = 0U; sample < SAMPLE_COUNT; ++sample) {
        for (u32 feature = 0U; feature < FEATURE_COUNT; ++feature) {
            input_ddr[sample][feature] = received_input[sample][feature];
        }
    }
}

static void initialize_output_buffer(void)
{
    for (u32 sample = 0U; sample < SAMPLE_COUNT; ++sample) {
        output_ddr[sample] = 0xA5U;
    }
}

/* ---------- Accelerator control ---------- */

static void load_weight_windows(XMlp_maxi_wrapper *accel)
{
    u32 neuron, feature, word, lane, packed;

    for (word = 0U; word < 4U; ++word) {
        packed = 0U;

        for (lane = 0U; lane < 4U; ++lane) {
            u32 element = word * 4U + lane;
            neuron = element / WEIGHT1_WIDTH;
            feature = element % WEIGHT1_WIDTH;

            packed |= (u32)csv_hidden_weights[feature][neuron] << (8U * lane);
        }

        XMlp_maxi_wrapper_WriteReg(
            accel->Control_BaseAddress,
            XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX1_BASE + 4U * word,
            packed);
    }

    packed = (u32)csv_output_weights[0][0] |
             ((u32)csv_output_weights[1][0] << 8U) |
             ((u32)csv_output_weights[2][0] << 16U);

    XMlp_maxi_wrapper_WriteReg(
        accel->Control_BaseAddress,
        XMLP_MAXI_WRAPPER_CONTROL_ADDR_WEIGHT_MATRIX2_BASE,
        packed);
}

static int start_and_wait(XMlp_maxi_wrapper *accel, u32 command, u32 *result)
{
    *result = 0xFFFFFFFFU;

    XMlp_maxi_wrapper_Set_command(accel, command);
    XMlp_maxi_wrapper_Start(accel);

    for (u32 spin = 0U; spin < WAIT_LIMIT; ++spin) {
        if (XMlp_maxi_wrapper_IsDone(accel) != 0U) {
            *result = XMlp_maxi_wrapper_Get_return(accel);
            return 0;
        }
    }

    return -1;
}

/* ---------- Validation / benchmark ---------- */

static void record_timing(timing_stats *stats, uint64_t ticks)
{
    stats->total += ticks;
    if (ticks < stats->minimum) stats->minimum = ticks;
    if (ticks > stats->maximum) stats->maximum = ticks;
}

static int check_predictions(const u8 predictions[SAMPLE_COUNT])
{
    for (u32 sample = 0U; sample < SAMPLE_COUNT; ++sample) {
        if (predictions[sample] != golden_labels[sample][0]) {
            return (int)sample;
        }
    }

    return -1;
}

static void print_predictions(const u8 predictions[SAMPLE_COUNT])
{
    xil_printf("PREDICTIONS_BEGIN\r\n");

    for (u32 sample = 0U; sample < SAMPLE_COUNT; ++sample) {
        xil_printf("%d", (int)predictions[sample]);

        if (sample + 1U == SAMPLE_COUNT) {
            xil_printf("\r\n");
        } else {
            xil_printf(",");
        }
    }

    xil_printf("PREDICTIONS_END\r\n");
}

static void print_timing(const char *name, const timing_stats *stats)
{
    uint64_t mean_ticks = stats->total / MLP_REPETITIONS;
    uint64_t mean_ns =
        mean_ticks * UINT64_C(1000000000) / BENCH_COUNTS_PER_SECOND;

    printf("%s,%s,%u,%u,%u,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\r\n",
           MLP_VARIANT,
           name,
           (unsigned)MLP_REPETITIONS,
           (unsigned)SAMPLE_COUNT,
           (unsigned)BENCH_COUNTS_PER_SECOND,
           stats->total,
           stats->minimum,
           stats->maximum,
           mean_ns);
}

static int run_benchmarks(XMlp_maxi_wrapper *accel)
{
    BenchTime start, end;
    u32 status;
    u8 visible_output[SAMPLE_COUNT];

    timing_stats run = {0U, UINT64_MAX, 0U};
    timing_stats batch = {0U, UINT64_MAX, 0U};

    /* 5 warmups */
    for (unsigned i = 0U; i < 5U; ++i) {
        if (start_and_wait(accel, CMD_RUN, &status) != 0 ||
            status != (STATUS_WEIGHTS_READY | STATUS_OUTPUT_VALID)) {
            printf("FAIL: warmup iteration=%u status=%u\r\n", i, status);
            return 1;
        }

        Xil_DCacheInvalidateRange((INTPTR)output_ddr, sizeof(output_ddr));

        int bad = check_predictions(output_ddr);
        if (bad >= 0) {
            printf("FAIL: warmup iteration=%u sample=%d\r\n", i, bad);
            return 1;
        }
    }

    /* Metric A: PS-observed RUN latency */
    for (unsigned i = 0U; i < MLP_REPETITIONS; ++i) {
        start = bench_get_time();

        int rc = start_and_wait(accel, CMD_RUN, &status);
        int ok = rc == 0 &&
                 status == (STATUS_WEIGHTS_READY | STATUS_OUTPUT_VALID);

        end = bench_get_time();

        if (!ok) {
            printf("FAIL: run_ps_observed iteration=%u status=%u\r\n", i, status);
            return 1;
        }

        record_timing(&run, end - start);

        Xil_DCacheInvalidateRange((INTPTR)output_ddr, sizeof(output_ddr));

        int bad = check_predictions(output_ddr);
        if (bad >= 0) {
            printf("FAIL: run_ps_observed iteration=%u sample=%d\r\n", i, bad);
            return 1;
        }
    }

    /* Metric B: full CPU-input to CPU-visible-output path */
    for (unsigned i = 0U; i < MLP_REPETITIONS; ++i) {
        start = bench_get_time();

        copy_received_input_to_ddr();
        Xil_DCacheFlushRange((INTPTR)input_ddr, sizeof(input_ddr));

        int rc = start_and_wait(accel, CMD_RUN, &status);

        if (rc == 0 &&
            status == (STATUS_WEIGHTS_READY | STATUS_OUTPUT_VALID)) {
            Xil_DCacheInvalidateRange((INTPTR)output_ddr, sizeof(output_ddr));

            for (u32 sample = 0U; sample < SAMPLE_COUNT; ++sample) {
                visible_output[sample] = output_ddr[sample];
            }
        }

        end = bench_get_time();

        if (rc != 0 ||
            status != (STATUS_WEIGHTS_READY | STATUS_OUTPUT_VALID)) {
            printf("FAIL: batch_input_to_output iteration=%u status=%u\r\n",
                   i, status);
            return 1;
        }

        record_timing(&batch, end - start);

        int bad = check_predictions(visible_output);
        if (bad >= 0) {
            printf("FAIL: batch_input_to_output iteration=%u sample=%d\r\n",
                   i, bad);
            return 1;
        }
    }

    printf("PASS: 64/64 labels in warmup and all measured batches\r\n");
    printf("variant,test,iterations,batch_samples,timer_hz,total_ticks,min_ticks,max_ticks,mean_ns\r\n");

    print_timing("run_ps_observed", &run);
    print_timing("batch_input_to_output", &batch);

    return 0;
}

int main(void)
{
    XMlp_maxi_wrapper accel;
    XMlp_maxi_wrapper_Config config = {0};
    u32 status;

    xil_printf("\r\n=== P3 MLP UART + BENCHMARK ===\r\n");

    bench_timer_enable();

    /* quick sanity check: timer must advance */
    {
        BenchTime t0 = bench_get_time();
        for (volatile u32 i = 0U; i < 100000U; ++i) {
        }
        BenchTime t1 = bench_get_time();

        printf("timer_sanity_ticks=%" PRIu64 " timer_hz=%u\r\n",
               (uint64_t)(t1 - t0),
               (unsigned)BENCH_COUNTS_PER_SECOND);

        if (t1 == t0) {
            xil_printf("TIMER FAIL: global timer is not advancing\r\n");
            return 1;
        }
    }

    if (receive_dataset_from_uart() != 0) {
        xil_printf("No dataset loaded. Program stopped.\r\n");
        return 1;
    }

    config.Control_BaseAddress = XPAR_MLP_MAXI_WRAPPER_0_BASEADDR;

    if (XMlp_maxi_wrapper_CfgInitialize(&accel, &config) != XST_SUCCESS) {
        xil_printf("Accelerator Initialize FAIL\r\n");
        return 1;
    }

    if (!buffer_is_in_ddr(input_ddr, sizeof(input_ddr)) ||
        !buffer_is_in_ddr(output_ddr, sizeof(output_ddr))) {
        xil_printf("DDR buffer address FAIL\r\n");
        return 1;
    }

    copy_received_input_to_ddr();
    initialize_output_buffer();

    Xil_DCacheFlushRange((INTPTR)input_ddr, sizeof(input_ddr));
    Xil_DCacheFlushRange((INTPTR)output_ddr, sizeof(output_ddr));

    BenchTime weight_start = bench_get_time();

    load_weight_windows(&accel);

    if (start_and_wait(&accel, CMD_LOAD_WEIGHTS, &status) != 0 ||
        status != STATUS_WEIGHTS_READY) {
        xil_printf("LOAD_WEIGHTS FAIL, status=%d\r\n", (int)status);
        return 1;
    }

    BenchTime weight_end = bench_get_time();

    printf("weight_setup_ticks=%" PRIu64 " timer_hz=%u\r\n",
           (uint64_t)(weight_end - weight_start),
           (unsigned)BENCH_COUNTS_PER_SECOND);

    XMlp_maxi_wrapper_Set_input_ddr(&accel, (u64)(UINTPTR)input_ddr);
    XMlp_maxi_wrapper_Set_output_ddr(&accel, (u64)(UINTPTR)output_ddr);
    XMlp_maxi_wrapper_Set_sample_count(&accel, SAMPLE_COUNT);

    if (start_and_wait(&accel, CMD_RUN, &status) != 0 ||
        status != (STATUS_WEIGHTS_READY | STATUS_OUTPUT_VALID)) {
        xil_printf("RUN FAIL, status=%d\r\n", (int)status);
        return 1;
    }

    Xil_DCacheInvalidateRange((INTPTR)output_ddr, sizeof(output_ddr));

    print_predictions(output_ddr);

    return run_benchmarks(&accel);
}
