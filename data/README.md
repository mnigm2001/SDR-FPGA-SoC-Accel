# Regression data

`fir_decimator_vectors.txt` is a small, generated, synthetic FIR fixture. It
contains no radio recording. Reproduce it from the repository root:

```sh
python3 model/generate_fir_vectors.py
python3 model/generate_fir_vectors.py --check
```

Commit the generator and its vectors together. The Python freshness check catches
stale fixture content; the C++ regression independently checks the implementation
against those expected values. Neither requires an RTL-SDR or large capture.

## Text format: SDR_FIR_V1

The first token is `SDR_FIR_V1`, followed by the number of cases. Each case has:

| Row | Meaning |
| --- | --- |
| `case NAME` | Stable case identifier |
| `decimation D` | Positive integer decimation factor |
| `coefficients N ...` | N FIR coefficients, current-sample coefficient first |
| `initial_history N ...` | N = taps - 1 samples, oldest first |
| `input N ...` | Complete input stream for this case |
| `block_lengths N ...` | N block lengths summing to input size; each aligns to D |
| `expected_output N ...` | FIR results at stream input indices 0, D, 2D, ... |
| `final_history N ...` | Final taps - 1 samples, oldest first |
| `end` | Case terminator |

Vector lengths may be zero. A zero block length must clear the output without
advancing history. Samples and coefficients are exact binary fractions rendered
as decimal text; expected results come from exact rational arithmetic. No FIR
tail is appended. Cases exercise 100 samples / decimation 10 / 13 taps, short
blocks, one tap, and empty input.

## Legacy files and missing captures

`data/` inside this directory contains historical plotting scripts and a text
debug log. See [its notes](data/simple_readme.txt). It does not contain the raw
IQ recordings referenced by the original Python models. Generated audio, plots,
and large captures should remain outside version control. Record format, sample
rate, frequency, duration, and provenance alongside any future capture used for
end-to-end tests.

## Planned custom-board evidence

For [Stages E/F/G](../doc/custom-hardware.md), keep measurement records tied to
the board revision, firmware/bitstream, input provenance, setup, duration, and
the acceptance limits being checked. Small deterministic vectors can be tracked
here. Link large captures and instrument exports from a revisioned test report,
with hashes and retrieval information, rather than committing them by default.
No custom-board measurements are included in the current data.
