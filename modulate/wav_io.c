#include "wav_io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

wav_handle_t* open_wav(const char *filename) {
    wav_handle_t *handle = calloc(1, sizeof(wav_handle_t));
    if (!handle) return NULL;

    handle->file = sf_open(filename, SFM_READ, &handle->info);
    if (!handle->file) {
        fprintf(stderr, "Error: Could not open wav file %s: %s\n", filename, sf_strerror(NULL));
        free(handle);
        return NULL;
    }

    // Req5: Must be signed PCM16
    int format = handle->info.format & SF_FORMAT_SUBMASK;
    if (format != SF_FORMAT_PCM_16) {
        fprintf(stderr, "Error: Input file %s is not signed PCM16.\n", filename);
        sf_close(handle->file);
        free(handle);
        return NULL;
    }

    return handle;
}

void close_wav(wav_handle_t *handle) {
    if (handle) {
        sf_close(handle->file);
        free(handle);
    }
}

long read_wav_mono(wav_handle_t *handle, float *buffer, long num_samples) {
    if (handle->info.channels == 1) {
        return sf_read_float(handle->file, buffer, num_samples);
    } else if (handle->info.channels == 2) {
        float *stereo_buf = malloc(sizeof(float) * num_samples * 2);
        if (!stereo_buf) return 0;
        long read = sf_readf_float(handle->file, stereo_buf, num_samples);
        for (long i = 0; i < read; i++) {
            // Req6: Mix down to mono without clipping. 0.5 * (L+R) avoids clipping if L, R are in [-1, 1].
            buffer[i] = (stereo_buf[i*2] + stereo_buf[i*2+1]) * 0.5f;
        }
        free(stereo_buf);
        return read;
    } else {
        fprintf(stderr, "Error: Only mono and stereo input files are supported.\n");
        return 0;
    }
}

long read_wav_stereo(wav_handle_t *handle, float *buffer, long num_frames) {
    if (handle->info.channels != 2) {
        // If mono, replicate to stereo
        float *mono_buf = malloc(sizeof(float) * num_frames);
        if (!mono_buf) return 0;
        long read = sf_read_float(handle->file, mono_buf, num_frames);
        for (long i = 0; i < read; i++) {
            buffer[i*2] = mono_buf[i];
            buffer[i*2+1] = mono_buf[i];
        }
        free(mono_buf);
        return read;
    }
    return sf_readf_float(handle->file, buffer, num_frames);
}
