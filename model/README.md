# DSP models and reference vectors

Run the following commands from the repository root. The current FIR reference
needs only Python 3 and its standard library:

```sh
python3 model/generate_fir_vectors.py
python3 model/generate_fir_vectors.py --check
```

Generation writes `data/fir_decimator_vectors.txt`. `--check` compares that file
byte for byte with regenerated content and exits nonzero when it is missing or
stale; it does not write. Use `--output /path/to/vectors.txt` to generate or check
another file. Paths default relative to the script location, not the working
directory.

The reference uses `fractions.Fraction` to compute exact FIR results before
serializing decimals. Inputs and coefficients are deterministic binary fractions;
there is no random seed or dependence on NumPy, SciPy, or RF hardware. Cases cover
the original aligned overflow size, short aligned blocks, a single-tap filter,
and empty input. Partition lists insert empty blocks into continuous streams.
The C++ test reads committed vectors and compares both output and final history.

The reference contract matches `convolveBlockFastFIR`: block lengths are
divisible by the decimation factor; history has `taps - 1` samples in oldest-first
order; output uses phase zero and does not flush the trailing FIR response.
Invalid calls are checked separately by the C++ tests.

## File-based receiver models

The `fmMonoBasic.py`, `fmMonoAnim.py`, `fmMonoBlock.py`, `stereo.py`,
`fmRDS.py`, and `fmSupportLib.py` scripts provide experimental DSP paths. They use
NumPy, SciPy, and Matplotlib. Several read hardcoded paths such as
`../data/iq_samples/samples0.raw`, `samples8.raw`, or `stereo_l0_r9.raw`
when launched from `model/`; those recordings are not included in this checkout.
`testing.py` is an original scratch script, not part of the automated suite.

Models with selectable processing paths use `use_custom_dsp`: zero selects the
SciPy/reference path, and one selects the custom DSP path. Defaults and branch
behavior are preserved. Capture paths use `data/iq_samples/` relative to the
repository root; launch these scripts from `model/` to resolve their `../data/`
paths. The basic mono model includes a capture command in its module docstring.

Legacy filter settings differ from the active C++ receiver (for example, 151
versus 13 RF taps). These scripts are not yet a parameter-matched end-to-end
receiver oracle. The exact FIR fixture generator is independent of them and
does not establish mono/stereo audio quality or RDS decoding.

## Planned hardware verification

The [three custom PCB milestones](../doc/custom-hardware.md) will reuse reference
models where their processing boundaries match. Fixed-point widths, rounding,
saturation, framing, and comparison tolerances must be specified before adding
hardware-specific vectors. The current FIR vectors remain a float-domain block
reference; they do not constitute physical board validation.
