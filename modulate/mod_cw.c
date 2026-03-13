#include "modulators.h"
#include "utils.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

void run_cw(const options_t *opts) {
    FILE *out = opts->out_file ? fopen(opts->out_file, "wb") : stdout;
    if (!out) {
        perror("Error opening output file");
        return;
    }

    iq_buffer_t iq_buf;
    iq_buffer_init(&iq_buf, out);

    struct timespec start;
    clock_gettime(CLOCK_REALTIME, &start);

    long num_samples = (long)opts->sample_rate * opts->cw_duration / 1000;
    double phase_step = 2.0 * M_PI * opts->offset / opts->sample_rate;
    float rot_re = (float)cos(phase_step);
    float rot_im = (float)sin(phase_step);
    float osc_re = 1.0f;
    float osc_im = 0.0f;
    float amp = opts->cw_amplitude / 127.0f;

    for (long i = 0; i < num_samples; i++) {
        iq_buffer_write(&iq_buf, amp * osc_re, amp * osc_im);

        float next_re = osc_re * rot_re - osc_im * rot_im;
        float next_im = osc_re * rot_im + osc_im * rot_re;
        osc_re = next_re;
        osc_im = next_im;

        if (i % 2000 == 0) {
            float mag = sqrtf(osc_re * osc_re + osc_im * osc_im);
            osc_re /= mag;
            osc_im /= mag;
        }
    }

    iq_buffer_flush(&iq_buf);
    if (opts->out_file) fclose(out);
    report_progress(start, num_samples * 2);
}
