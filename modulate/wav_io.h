#ifndef WAV_IO_H
#define WAV_IO_H

#include <sndfile.h>
#include <stdint.h>

typedef struct {
    SNDFILE *file;
    SF_INFO info;
} wav_handle_t;

wav_handle_t* open_wav(const char *filename);
void close_wav(wav_handle_t *handle);
long read_wav_mono(wav_handle_t *handle, float *buffer, long num_samples);
long read_wav_stereo(wav_handle_t *handle, float *buffer, long num_frames);

#endif
