#include "modulators.h"
#include "wav_io.h"
#include "utils.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define BUF_SIZE 1024

void run_wfms(const options_t *opts) {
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

    float audio_buf[BUF_SIZE * 2];
    long read;
    long bytes_written = 0;

    double deviation = 75000.0;
    float osc_re = 1.0f;
    float osc_im = 0.0f;

    double audio_time = 0;
    double inv_sample_rate = 1.0 / opts->sample_rate;
    double wav_dt = 1.0 / wav->info.samplerate;

    float prev_l = 0, curr_l = 0;
    float prev_r = 0, curr_r = 0;
    long wav_idx = -1;

    float l_prev_in = 0, r_prev_in = 0;
    float tau = 75e-6f;
    float pre_emp_k = (float)(tau / wav_dt);

    float l_lpf_state = 0, r_lpf_state = 0;
    float lpf_alpha = (float)(2.0 * M_PI * 15000.0 / wav->info.samplerate);
    if (lpf_alpha > 1.0f) lpf_alpha = 1.0f;

    double composite_dt = 1.0 / 500000.0; // 500kHz update rate for composite

    while ((read = read_wav_stereo(wav, audio_buf, BUF_SIZE)) > 0) {
        for (int i = 0; i < read; i++) {
            float l = audio_buf[i*2];
            float r = audio_buf[i*2+1];
            
            // Pre-emphasis
            float l_pre = l + pre_emp_k * (l - l_prev_in);
            float r_pre = r + pre_emp_k * (r - r_prev_in);
            l_prev_in = l; r_prev_in = r;

            // Hard limiter at 1.0
            if (l_pre > 1.0f) l_pre = 1.0f;
            if (l_pre < -1.0f) l_pre = -1.0f;
            if (r_pre > 1.0f) r_pre = 1.0f;
            if (r_pre < -1.0f) r_pre = -1.0f;

            // 15kHz LPF
            l_lpf_state += lpf_alpha * (l_pre - l_lpf_state);
            r_lpf_state += lpf_alpha * (r_pre - r_lpf_state);
            l_pre = l_lpf_state;
            r_pre = r_lpf_state;

            prev_l = curr_l; curr_l = l_pre;
            prev_r = curr_r; curr_r = r_pre;
            wav_idx++;

            double next_wav_time = (wav_idx + 1) * wav_dt;
            
            while (audio_time < next_wav_time) {
                // Generate composite signal parameters at 500kHz
                float fract = (float)((audio_time - wav_idx * wav_dt) / wav_dt);
                float val_l = prev_l + (curr_l - prev_l) * fract;
                float val_r = prev_r + (curr_r - prev_r) * fract;
                float m = (val_l + val_r) * 0.5f;
                float s = (val_l - val_r) * 0.5f;

                double pilot_phase = 2.0 * M_PI * 19000.0 * audio_time;
                double sub_phase = 2.0 * M_PI * 38000.0 * audio_time;
                float composite = 0.9f * m + 0.1f * (float)sin(pilot_phase) + 0.9f * s * (float)sin(sub_phase);

                double phase_step = 2.0 * M_PI * (opts->offset + deviation * composite) / opts->sample_rate;
                float rot_re = (float)cos(phase_step);
                float rot_im = (float)sin(phase_step);

                // Run at 10MHz for the duration of one composite sample (20 samples)
                double end_comp_time = audio_time + composite_dt;
                if (end_comp_time > next_wav_time) end_comp_time = next_wav_time;

                while (audio_time < end_comp_time) {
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
    }

    iq_buffer_flush(&iq_buf);
    if (opts->out_file) fclose(out);
    close_wav(wav);
    report_progress(start_time, bytes_written);
}
