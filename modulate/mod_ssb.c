#include "modulators.h"
#include "wav_io.h"
#include "utils.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BUF_SIZE 1024
#define HILBERT_TAP_COUNT 101

static void generate_hilbert_taps(float *taps, int n) {
    int mid = n / 2;
    for (int i = 0; i < n; i++) {
        int k = i - mid;
        if (k == 0 || (k % 2 == 0)) {
            taps[i] = 0;
        } else {
            float w = 0.54f - 0.46f * (float)cos(2.0 * M_PI * i / (n - 1));
            taps[i] = (float)(2.0 / (M_PI * k)) * w;
        }
    }
}

static float apply_fir(const float *taps, float *state, int n, float new_sample) {
    memmove(state, state + 1, (n - 1) * sizeof(float));
    state[n - 1] = new_sample;
    float out = 0;
    for (int i = 0; i < n; i++) {
        out += taps[i] * state[i];
    }
    return out;
}

void run_ssb_common(const options_t *opts, bool usb) {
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

    double phase_step = 2.0 * M_PI * opts->offset / opts->sample_rate;
    float osc_re = 1.0f;
    float osc_im = 0.0f;
    float rot_re = (float)cos(phase_step);
    float rot_im = (float)sin(phase_step);

    double audio_time = 0;
    double inv_sample_rate = 1.0 / opts->sample_rate;
    double wav_dt = 1.0 / wav->info.samplerate;

    float taps[HILBERT_TAP_COUNT];
    generate_hilbert_taps(taps, HILBERT_TAP_COUNT);
    float hilbert_state[HILBERT_TAP_COUNT] = {0};
    float delay_state[HILBERT_TAP_COUNT] = {0};

    float lpf_state = 0;
    float alpha = (float)(2.0 * M_PI * 3000.0 / wav->info.samplerate);
    if (alpha > 1.0f) alpha = 1.0f;

    float prev_real = 0, curr_real = 0;
    float prev_imag = 0, curr_imag = 0;
    long wav_idx = -1;

    while ((read = read_wav_mono(wav, audio_buf, BUF_SIZE)) > 0) {
        for (int i = 0; i < read; i++) {
            lpf_state += alpha * (audio_buf[i] - lpf_state);
            float filtered = lpf_state;

            float im = apply_fir(taps, hilbert_state, HILBERT_TAP_COUNT, filtered);
            memmove(delay_state, delay_state + 1, (HILBERT_TAP_COUNT - 1) * sizeof(float));
            delay_state[HILBERT_TAP_COUNT - 1] = filtered;
            float re = delay_state[HILBERT_TAP_COUNT / 2];

            prev_real = curr_real;
            curr_real = re;
            prev_imag = curr_imag;
            curr_imag = im;
            wav_idx++;

            double next_wav_time = (wav_idx + 1) * wav_dt;
            while (audio_time < next_wav_time) {
                float fract = (float)((audio_time - wav_idx * wav_dt) / wav_dt);
                float val_re = prev_real + (curr_real - prev_real) * fract;
                float val_im = prev_imag + (curr_imag - prev_imag) * fract;

                float out_i, out_q;
                if (usb) {
                    // USB: Re*cos + Im*sin (Swapped from LSB)
                    out_i = val_re * osc_re + val_im * osc_im;
                    out_q = val_re * osc_im - val_im * osc_re;
                } else {
                    // LSB: Re*cos - Im*sin (Swapped from USB)
                    out_i = val_re * osc_re - val_im * osc_im;
                    out_q = val_re * osc_im + val_im * osc_re;
                }

                iq_buffer_write(&iq_buf, out_i, out_q);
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

void run_lsb(const options_t *opts) { run_ssb_common(opts, false); }
void run_usb(const options_t *opts) { run_ssb_common(opts, true); }
