#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "xil_cache.h"
#include "xil_printf.h"
#include "xiltimer.h"
#include "mlp_soft.h"
#include "soft_model.h"
#include "uart_protocol.h"

static uint8_t samples[SOFT_BATCH_CAPACITY][SOFT_FEATURES];
static uint32_t encoded_outputs[SOFT_BATCH_CAPACITY];
static uint8_t predicted_labels[SOFT_BATCH_CAPACITY];

/* Poll the BSP's stdin UART. Discard a malformed line all the way to LF. */
static int receive_line(char line[SOFT_LINE_CAPACITY])
{
    unsigned length = 0;
    int invalid = 0;
    for (;;) {
        unsigned char c = (unsigned char)inbyte();
        if (c == '\n') {
            line[length] = '\0';
            return !invalid;
        }
        if (c == '\r') continue;
        if (c < 32U || c > 126U || length + 1U >= SOFT_LINE_CAPACITY) {
            invalid = 1;
        } else if (!invalid) {
            line[length++] = (char)c;
        }
    }
}

static void ready(void)
{
    printf("READY,MLP1,%u\r\n", SOFT_BATCH_CAPACITY);
    fflush(stdout);
}

int main(void)
{
    char line[SOFT_LINE_CAPACITY];
    Xil_ICacheEnable();
    Xil_DCacheEnable();
    ready();

    for (;;) {
        unsigned count, received;
        XTime start, end;
        uint64_t ticks;
        int restart = 0;

        if (!receive_line(line)) {
            printf("ERR,LINE\r\n");
            fflush(stdout);
            continue;
        }
        if (line[0] == '\0') continue;
        if (strcmp(line, "PING") == 0) {
            ready();
            continue;
        }
        if (!soft_parse_run(line, &count)) {
            printf("ERR,COMMAND\r\n");
            fflush(stdout);
            continue;
        }
        printf("BEGIN,%u\r\n", count);
        fflush(stdout);

        for (received = 0; received < count;) {
            int valid = receive_line(line);
            /* PING also abandons an incomplete batch without a board reset. */
            if (valid && strcmp(line, "PING") == 0) {
                ready();
                restart = 1;
                break;
            }
            if (!valid || !soft_parse_sample(line, samples[received])) {
                printf("ERR,ROW,%u\r\n", received + 1U);
                fflush(stdout);
                continue;
            }
            ++received;
            printf("ACK,%u\r\n", received);
            fflush(stdout);
        }
        if (restart) continue;

        /* Input reception and result transmission are outside this interval. */
        XTime_GetTime(&start);
        mlp_soft_batch(samples, count, soft_hidden_weights, soft_output_weights,
                       soft_sigmoid, encoded_outputs, predicted_labels);
        XTime_GetTime(&end);
        ticks = (uint64_t)(end - start);

        for (received = 0; received < count; ++received) {
            printf("RESULT,%u,%lu,%u\r\n", received + 1U,
                   (unsigned long)encoded_outputs[received],
                   (unsigned)predicted_labels[received]);
        }
        /* Host converts ticks to time, avoiding integer-macro precedence bugs. */
        printf("TIME,%llu,%llu\r\n", (unsigned long long)ticks,
               (unsigned long long)(COUNTS_PER_SECOND));
        printf("DONE,%u\r\n", count);
        fflush(stdout);
    }
}
