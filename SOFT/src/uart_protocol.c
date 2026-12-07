#include "uart_protocol.h"
#include <string.h>

/* Check before multiplying so even an arbitrarily long number cannot wrap. */
static int parse_unsigned(const char **cursor, unsigned limit, unsigned *value)
{
    const char *p = *cursor;
    unsigned number = 0;
    if (*p < '0' || *p > '9') return 0;
    do {
        unsigned digit = (unsigned)(*p - '0');
        if (number > limit / 10U ||
            (number == limit / 10U && digit > limit % 10U)) return 0;
        number = number * 10U + digit;
        ++p;
    } while (*p >= '0' && *p <= '9');
    *cursor = p;
    *value = number;
    return 1;
}

int soft_parse_run(const char *line, unsigned *count)
{
    unsigned parsed;
    const char *p;
    if (strncmp(line, "RUN,", 4) != 0) return 0;
    p = line + 4;
    if (!parse_unsigned(&p, SOFT_BATCH_CAPACITY, &parsed) ||
        *p != '\0' || parsed == 0U) return 0;
    *count = parsed;
    return 1;
}

int soft_parse_sample(const char *line, uint8_t sample[SOFT_FEATURES])
{
    const char *p = line;
    uint8_t parsed[SOFT_FEATURES];
    unsigned feature;
    for (feature = 0; feature < SOFT_FEATURES; ++feature) {
        unsigned value;
        if (!parse_unsigned(&p, 255U, &value)) return 0;
        parsed[feature] = (uint8_t)value;
        if (feature + 1U < SOFT_FEATURES) {
            if (*p != ',') return 0;
            ++p;
        } else if (*p != '\0') {
            return 0;
        }
    }
    memcpy(sample, parsed, sizeof(parsed));
    return 1;
}
