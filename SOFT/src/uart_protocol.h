#ifndef UART_PROTOCOL_H
#define UART_PROTOCOL_H

#include <stdint.h>
#include "mlp_soft.h"

#define SOFT_BATCH_CAPACITY 64U
#define SOFT_LINE_CAPACITY 96U

int soft_parse_run(const char *line, unsigned *count);
int soft_parse_sample(const char *line, uint8_t sample[SOFT_FEATURES]);

#endif
