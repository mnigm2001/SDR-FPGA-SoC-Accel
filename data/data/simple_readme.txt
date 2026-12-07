Legacy plotting and debug files
==============================

This nested data/data directory preserves the original coursework artifacts:

- example.gnuplot: plot layout for demod_time.dat, demod_freq.dat, demod_psd.dat.
- mono_psd.gnuplot: plot layout for mono_demod.dat and mono_filt.dat.
- pipeData.txt: historical text output containing labels and printed vectors;
  it is a debugging log, not an unsigned-byte IQ recording or a test oracle.

The gnuplot paths are relative to the process working directory. They refer to
../data/*.dat, so launching from model/ resolves them to the top-level data/
directory. The required .dat outputs are not committed here.

The original Python models reference ../data/lab3_iq_samples/*.raw when run
from model/. Those recordings are absent from this checkout; the old suggestion
to put iq_samples.raw here does not match those hardcoded paths.

Current automated FIR tests use ../fir_decimator_vectors.txt instead. Its format
and regeneration commands are documented in ../README.md. Keep new large raw
captures and generated .png, .wav, .bin files outside version control.
