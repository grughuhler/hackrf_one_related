This directory contains program gen_cw.

It creates IQ data files for transmission on the HackRF_one software
defined radio device.  See YouTube video: https://youtu.be/20_xLExipms

The out file will contain one or more sine waves with frequencies
given by the offset list following -o.

Usage: ./gen_cw [options]
Options:
  -o <Hz,Hz...> Comma-separated offset frequencies (default: 100000)
  -s <sps>      Sample rate in samples per second (default: 10000000)
  -a <amp>      Amplitude per tone (0 to 127) or 'auto' (default: 100)
  -d <ms>       Duration in milliseconds (default: 1000)
  -f <file>     Output file (default: standard output)
  -h            Print this help

Example generating three sine waves at 10,000,000 samples per second
and a total length of 2 seconds:

./gen_cw -s 10000000 -o -100000,200000,3200000 -d 2000 -a auto -f example.iq
Generating Multi-Tone CW Signal:
  Sample Rate: 10000000 Hz
  Amplitude:   42.33 (Auto-scaled for 3 tones)
  Duration:    2000 ms
  Tones (3):   -100000 Hz 200000 Hz 3200000 Hz 
  Output File: example.iq

You can transmit this with

  hackrf_transfer -x 40 -R -f 200e6 -t example.iq

and expect to see sine waves (unmodulated carriers) at

  199.9 MHz
  200.2 MHz
  203.2 MHz

The frequencies are offset from the 200 MHz transmit frequency
specified by the -f in hackrf_transfer.

Note that HackRF One IQ files are binary files with I and Q samples
interleaved (I0, Q0, I1, Q1, ...) where I and Q samples are signed
8-bit values.
