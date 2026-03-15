#include "modulators.h"
#include "wav_io.h"
#include "utils.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define BUF_SIZE 1024

void run_nfm(const options_t *opts) {
    wav_handle_t *wav = open_wav(opts->input_file);
    if (!wav) return;

    FILE *out = opts->out_file ? fopen(opts->out_file, "wb") : stdout;
    if (!out) {
        perror("Error opening output file");
        close_wav(wav);
        return;
    }

    iq_buffer_t iq_buf;
    iq_buffer_init(&iq_buf, out);

    struct timespec start_time;
    clock_gettime(CLOCK_REALTIME, &start_time);

    float audio_buf[BUF_SIZE];
    long read;
    long bytes_written = 0;

    double deviation = 3000.0;
    float osc_re = 1.0f;
    float osc_im = 0.0f;

    double audio_time = 0;
    double inv_sample_rate = 1.0 / opts->sample_rate;
    double wav_dt = 1.0 / wav->info.samplerate;

    float prev_sample = 0;
    float curr_sample = 0;
    long wav_idx = -1;

    float lpf_state = 0;
    float alpha = (float)(2.0 * M_PI * 3000.0 / wav->info.samplerate);
    if (alpha > 1.0f) alpha = 1.0f;

    float pre_emp_state = 0;
    float tau = 750e-6f;
    float pre_emp_k = (float)(tau / wav_dt);

    while ((read = read_wav_mono(wav, audio_buf, BUF_SIZE)) > 0) {
        for (int i = 0; i < read; i++) {
            float in = audio_buf[i];

            // Pre-emphasis
            float pre = in + pre_emp_k * (in - pre_emp_state);
            pre_emp_state = in;

            // Hard limiter at 1.0
            if (pre > 1.0f) pre = 1.0f;
            if (pre < -1.0f) pre = -1.0f;

            // 3kHz LPF (Splatter filter)
            lpf_state += alpha * (pre - lpf_state);
            float filtered = lpf_state;

            prev_sample = curr_sample;
            curr_sample = filtered;
            wav_idx++;

            double next_wav_time = (wav_idx + 1) * wav_dt;
            
            // For this audio sample interval, the deviation is roughly constant or we can interpolate.
            // To be fast, let's update the rotation factor once per wav sample interval.
            // Or better, per output sample but with a faster method.
            // But 44.1k/s is fast enough for the 20s limit.
            
            float avg_audio = (prev_sample + curr_sample) * 0.5f;
            double current_phase_step = 2.0 * M_PI * (opts->offset + deviation * avg_audio) / opts->sample_rate;
            float rot_re = (float)cos(current_phase_step);
            float rot_im = (float)sin(current_phase_step);

            while (audio_time < next_wav_time) {
                iq_buffer_write(&iq_buf, osc_re, osc_im);
                bytes_written += 2;

                float next_re = osc_re * rot_re - osc_im * rot_im;
                float next_im = osc_re * rot_im + osc_im * rot_re;
                osc_re = next_re;
                osc_im = next_im;

                if (bytes_written % 4000 == 0) {
                    float mag = 1.0f / sqrtf(osc_re * osc_re + osc_im * osc_im);
                    osc_re *= mag;
                    osc_im *= mag;
                }
                audio_time += inv_sample_rate;
            }
        }
    }

    iq_buffer_flush(&iq_buf);
    if (opts->out_file) fclose(out);
    close_wav(wav);
    report_progress(start_time, bytes_written);
}
