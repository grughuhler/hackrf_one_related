#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

long parse_freq(const char *str) {
    char *endptr;
    double val = strtod(str, &endptr);
    if (endptr == str) return -1;

    char suffix = toupper((unsigned char)*endptr);
    if (suffix == 'K') {
        val *= 1000;
    } else if (suffix == 'M') {
        val *= 1000000;
    }

    return (long)round(val);
}

void iq_buffer_init(iq_buffer_t *b, FILE *out) {
    b->out = out;
    b->count = 0;
}

void iq_buffer_write(iq_buffer_t *b, float i, float q) {
    // Faster than round() for many cases
    float i_sc = i * 127.0f;
    float q_sc = q * 127.0f;
    if (i_sc > 127.0f) i_sc = 127.0f;
    if (i_sc < -127.0f) i_sc = -127.0f;
    if (q_sc > 127.0f) q_sc = 127.0f;
    if (q_sc < -127.0f) q_sc = -127.0f;

    b->buf[b->count++] = (int8_t)i_sc;
    b->buf[b->count++] = (int8_t)q_sc;

    if (b->count >= IQ_BUF_SIZE * 2) {
        fwrite(b->buf, 1, b->count, b->out);
        b->count = 0;
    }
}

void iq_buffer_flush(iq_buffer_t *b) {
    if (b->count > 0) {
        fwrite(b->buf, 1, b->count, b->out);
        b->count = 0;
    }
}

void report_progress(struct timespec start, long bytes_written) {
    struct timespec end;
    clock_gettime(CLOCK_REALTIME, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
    fprintf(stderr, "Modulation completed in %.3f seconds.\n", elapsed);
    fprintf(stderr, "Bytes written: %ld\n", bytes_written);
}
