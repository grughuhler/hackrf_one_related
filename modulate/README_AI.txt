This README was produced by the AI.  Look at README.txt first.
--------------------------------------------------------------
Modulate - Wav to IQ Converter for HackRF One

Overview:
Modulate is a C command line application that reads a WAV format audio file
and produces an IQ data file suitable for transmission using hackrf_transfer.
It supports various RF modulations: CW, AM, LSB, USB, DSB, NFM, and WFMS.

Installation of Dependencies:

Ubuntu/Debian:
    sudo apt-get update
    sudo apt-get install build-essential libsndfile1-dev libfftw3-dev

Fedora:
    sudo dnf install gcc make libsndfile-devel fftw-devel

Building:
To build the program, simply run:
    make

This will create an executable called "modulate".

Running:
Basic usage:
    ./modulate [options] input_wav_file

Options:
    --help                        Show help message
    --out=iq_file.iq              Specify output IQ file (default: stdout)
    --sample_rate=rate            IQ sample rate (default: 10,000,000)
    --offset=freq                 Frequency offset in Hz (default: 200,000)
    --modulation=mod              Modulation type: cw|am|lsb|usb|dsb|nfm|wfms
    --cw_amplitude=0-127          CW amplitude
    --cw_duration=ms              CW duration

Example:
    ./modulate --modulation=am --out=test.iq tests/speech_44110s.wav

Transmission using hackrf_transfer:
Once you have generated an IQ file (e.g., test.iq at 10MHz sample rate),
you can transmit it using:

    Note: In line below, human deleted "-a 1" and changed "-x 20" to
          "-x 30".  Both of these things are chosen according to
	  your antenna and other circumstances, but start with low
	  power transmission and increase only to what you need.

    hackrf_transfer -t test.iq -f 100000000 -s 10000000 -x 30

The receiver should be tuned to 100MHz + offset (e.g., 100.2 MHz).

Tests:
To run the included tests (modulating all files in the tests/ directory):
    make tests

To clean up generated test files:
    make clean_tests
