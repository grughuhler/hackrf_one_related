#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdint.h>
#include <time.h>

#define IQ_BUF_SIZE 65536

typedef struct {
    FILE *out;
    int8_t buf[IQ_BUF_SIZE * 2];
    int count;
} iq_buffer_t;

long parse_freq(const char *str);
void iq_buffer_init(iq_buffer_t *b, FILE *out);
void iq_buffer_write(iq_buffer_t *b, float i, float q);
void iq_buffer_flush(iq_buffer_t *b);
void report_progress(struct timespec start, long bytes_written);

#endif
