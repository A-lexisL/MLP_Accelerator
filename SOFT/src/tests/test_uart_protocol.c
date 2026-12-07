#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "uart_protocol.h"

int main(void)
{
    unsigned count = 999;
    uint8_t sample[7], before[7];
    const char *bad_rows[] = {
        "", "1,2,3,4,5,6", "1,2,3,4,5,6,7,8", "256,2,3,4,5,6,7",
        "-1,2,3,4,5,6,7", "+1,2,3,4,5,6,7", "1.5,2,3,4,5,6,7",
        "1,,3,4,5,6,7", "1,2,3,4,5,6,7x", "1,2,3,4,5,6,7 ",
        "9999999999999999999999,2,3,4,5,6,7"
    };
    const char *bad_commands[] = {"RUN,0", "RUN,65", "RUN,-1", "RUN,1x",
                                  "RUN,", "RUN,999999999999999", "PING"};
    unsigned i;
    assert(soft_parse_run("RUN,1", &count) && count == 1U);
    assert(soft_parse_run("RUN,64", &count) && count == 64U);
    for (i = 0; i < sizeof(bad_commands) / sizeof(bad_commands[0]); ++i)
        assert(!soft_parse_run(bad_commands[i], &count));
    assert(soft_parse_sample("0,255,1,128,200,20,7", sample));
    assert(sample[0] == 0 && sample[1] == 255 && sample[3] == 128);
    memcpy(before, sample, sizeof(sample));
    for (i = 0; i < sizeof(bad_rows) / sizeof(bad_rows[0]); ++i) {
        assert(!soft_parse_sample(bad_rows[i], sample));
        assert(memcmp(before, sample, sizeof(sample)) == 0);
    }
    puts("PASS: UART ranges, row shape, malformed input and overflow rejection");
    return 0;
}
