#!/usr/bin/env python3
"""Generate deterministic FIR decimator vectors using exact rational arithmetic.

Uses only the Python standard library. The checked-in vectors can be consumed
by C++ tests without a Python installation or a recorded RF capture.
"""

import argparse
from fractions import Fraction
from pathlib import Path
import sys


DEFAULT_OUTPUT = Path(__file__).resolve().parents[1] / "data" / "fir_decimator_vectors.txt"


def reference(input_samples, coefficients, history, decimation):
    """Return phase-zero FIR outputs and chronological history; do not flush a tail."""
    if decimation <= 0 or not coefficients:
        raise ValueError("positive decimation and nonempty coefficients are required")
    if len(history) != len(coefficients) - 1:
        raise ValueError("history must contain taps - 1 samples")
    if len(input_samples) % decimation:
        raise ValueError("input length must be divisible by decimation")

    stream = history + input_samples
    output = [
        sum(coefficients[k] * stream[n - k] for k in range(len(coefficients)))
        for n in range(len(history), len(stream), decimation)
    ]
    next_history = stream[-len(history):] if history else []
    return output, next_history


def samples(count):
    return [Fraction((i * 11) % 29 - 14, 16) for i in range(count)]


def render():
    cases = [
        ("original_overflow", 10, 13, [10, 0, 30, 60]),
        ("short_history", 2, 5, [2, 0, 2, 4, 4]),
        ("single_tap", 3, 1, [3, 0, 9]),
        ("empty_input", 5, 3, [0]),
    ]
    lines = ["SDR_FIR_V1", str(len(cases))]

    def vector(label, values):
        # Dyadic operands keep fixture decimals portable and exactly representable.
        fields = [label, str(len(values))] + [format(float(v), ".17g") for v in values]
        lines.append(" ".join(fields))

    for name, decimation, taps, blocks in cases:
        if any(count < 0 or count % decimation for count in blocks):
            raise ValueError("every block must align to decimation")
        coefficients = [Fraction((k * 7) % 19 - 9, 32) for k in range(taps)]
        history = [Fraction((i * 5) % 17 - 8, 8) for i in range(taps - 1)]
        input_samples = samples(sum(blocks))
        output, final_history = reference(input_samples, coefficients, history, decimation)
        lines.extend(["case " + name, "decimation " + str(decimation)])
        vector("coefficients", coefficients)
        vector("initial_history", history)
        vector("input", input_samples)
        vector("block_lengths", blocks)
        vector("expected_output", output)
        vector("final_history", final_history)
        lines.append("end")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--check", action="store_true", help="check freshness without writing")
    args = parser.parse_args()
    expected = render().encode("ascii")
    if args.check:
        if not args.output.is_file() or args.output.read_bytes() != expected:
            print("FIR vectors are missing or stale: " + str(args.output), file=sys.stderr)
            return 1
        print("FIR vectors match the exact rational reference: " + str(args.output))
    else:
        args.output.write_bytes(expected)
        print("Wrote FIR vectors: " + str(args.output))
    return 0


if __name__ == "__main__":
    sys.exit(main())
