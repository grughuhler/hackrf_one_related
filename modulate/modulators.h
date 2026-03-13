#ifndef MODULATORS_H
#define MODULATORS_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    char *out_file;
    long sample_rate;
    long offset;
    char *modulation;
    int cw_amplitude;
    int cw_duration;
    char *input_file;
} options_t;

void run_cw(const options_t *opts);
void run_am(const options_t *opts);
void run_lsb(const options_t *opts);
void run_usb(const options_t *opts);
void run_dsb(const options_t *opts);
void run_nfm(const options_t *opts);
void run_wfms(const options_t *opts);

#endif
