#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "modulators.h"
#include "utils.h"

void print_usage(const char *prog_name) {
    fprintf(stderr, "Usage: %s [options] input_wav_file_name\n", prog_name);
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  --help                        Show this help message\n");
    fprintf(stderr, "  --out=file                    IQ data file name (default: stdout)\n");
    fprintf(stderr, "  --sample_rate=val             Sample rate in Hz (default: 10,000,000)\n");
    fprintf(stderr, "  --offset=val                  Frequency offset in Hz (default: 200,000)\n");
    fprintf(stderr, "  --modulation=cw|am|lsb|usb|dsb|nfm|wfms (default: am)\n");
    fprintf(stderr, "  --cw_amplitude=0-127          CW amplitude (default: 100)\n");
    fprintf(stderr, "  --cw_duration=ms              CW duration in milliseconds (default: 1,000)\n");
}

int main(int argc, char *argv[]) {
    options_t opts = {
        .out_file = NULL,
        .sample_rate = 10000000,
        .offset = 200000,
        .modulation = "am",
        .cw_amplitude = 100,
        .cw_duration = 1000,
        .input_file = NULL
    };

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strncmp(argv[i], "--out=", 6) == 0) {
            opts.out_file = argv[i] + 6;
        } else if (strncmp(argv[i], "--sample_rate=", 14) == 0) {
            opts.sample_rate = parse_freq(argv[i] + 14);
        } else if (strncmp(argv[i], "--offset=", 9) == 0) {
            opts.offset = parse_freq(argv[i] + 9);
        } else if (strncmp(argv[i], "--modulation=", 13) == 0) {
            opts.modulation = argv[i] + 13;
        } else if (strncmp(argv[i], "--cw_amplitude=", 15) == 0) {
            opts.cw_amplitude = atoi(argv[i] + 15);
        } else if (strncmp(argv[i], "--cw_duration=", 14) == 0) {
            opts.cw_duration = atoi(argv[i] + 14);
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Error: Unknown option %s\n", argv[i]);
            return 1;
        } else {
            if (opts.input_file) {
                fprintf(stderr, "Error: Multiple input files specified.\n");
                return 1;
            }
            opts.input_file = argv[i];
        }
    }

    if (strcmp(opts.modulation, "cw") == 0) {
        if (opts.input_file) {
            fprintf(stderr, "Error: CW modulation does not take an input file.\n");
            return 1;
        }
    } else {
        if (!opts.input_file) {
            fprintf(stderr, "Error: No input wav file specified for modulation %s.\n", opts.modulation);
            return 1;
        }
    }

    if (strcmp(opts.modulation, "cw") != 0) {
        if (opts.cw_amplitude != 100) {
             fprintf(stderr, "Warning: --cw_amplitude has no effect on modulation %s.\n", opts.modulation);
        }
        if (opts.cw_duration != 1000) {
             fprintf(stderr, "Warning: --cw_duration has no effect on modulation %s.\n", opts.modulation);
        }
    }

    if (strcmp(opts.modulation, "cw") == 0) run_cw(&opts);
    else if (strcmp(opts.modulation, "am") == 0) run_am(&opts);
    else if (strcmp(opts.modulation, "lsb") == 0) run_lsb(&opts);
    else if (strcmp(opts.modulation, "usb") == 0) run_usb(&opts);
    else if (strcmp(opts.modulation, "dsb") == 0) run_dsb(&opts);
    else if (strcmp(opts.modulation, "nfm") == 0) run_nfm(&opts);
    else if (strcmp(opts.modulation, "wfms") == 0) run_wfms(&opts);
    else {
        fprintf(stderr, "Error: Unsupported modulation %s\n", opts.modulation);
        return 1;
    }

    return 0;
}
