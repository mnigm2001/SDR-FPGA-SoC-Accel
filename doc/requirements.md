# Operating requirements

## Build environment

The receiver requires CMake 3.14 or newer, a C++11 compiler, and platform thread
support. GoogleTest is needed only when testing is enabled; an installed CMake
package or a local source checkout supports offline builds. Python 3 is optional
for fixture freshness checks and requires no third-party packages for that task.
The file-based receiver models additionally use NumPy, SciPy, and Matplotlib.

## Data formats and operating modes

IQ input is unsigned 8-bit interleaved `I0 Q0 I1 Q1 ...`, read from standard
input. The C++ receiver selects mode and audio channel count as positional
arguments (`project <mode> <channels>`); channels are mono (1) or stereo (2).

The following table records the configuration in
[`src/project.cpp`](../src/project.cpp), not measured hardware performance:

| Mode | RF input samples/s | Intermediate samples/s | Audio frames/s | RF decimation | Audio conversion |
| --- | --- | --- | --- | --- | --- |
| 0 | 2,400,000 | 240,000 | 48,000 | 10 | Decimate by 5 |
| 1 | 1,440,000 | 288,000 | 48,000 | 5 | Decimate by 6 |
| 2 | 2,400,000 | 240,000 | 44,100 | 10 | Upsample 147 / decimate 800 |
| 3 | 960,000 | 320,000 | 44,100 | 3 | Upsample 441 / decimate 3200 |

The intended audio interface is signed 16-bit PCM, with interleaved left/right
samples for stereo. Output writes remain disabled and diagnostics still use
stdout. Restoring a clean PCM stream and validating arguments are tracked in
issue #4; the table is not an end-to-end acceptance result.

Model recordings belong under `data/iq_samples/`. Record sample rate, tuned
frequency, duration, byte format, and provenance alongside each external capture.
Large recordings and generated audio are not committed.

## FIR decimator contract

`convolveBlockFastFIR` requires a positive decimation factor and nonempty
coefficients. Input length must be divisible by decimation; upstream callers
must buffer partial blocks or reject them. History must contain exactly
`taps - 1` samples in oldest-first order.

Valid calls emit `input_size / decimation` samples at input positions
`0, D, 2D, ...`, without flushing the trailing FIR response. Short aligned blocks
are supported. Empty input clears output without advancing history. Output and
history cannot alias each other, the input, or the coefficients.

Invalid arguments raise `std::invalid_argument` before output or history is
modified. Validation occurs before the empty-input path. Calls on one stream
share history; separate streams require separate state.

## Integration completion criteria

- Input completion must signal the consumer, drain queued blocks, and join
  threads; normal EOF must return success. Current behavior is tracked in #3.
- Audio output must contain only PCM with the selected rate/channel format,
  with diagnostics on stderr and output failures reported (#4).
- Deterministic end-to-end mono/stereo IQ tests must validate output length,
  recovered frequencies, continuity, and stereo separation (#5).
- Automated build, regression, and sanitizer checks must run in CI (#6).
- A new hardware baseline must record device health, capture parameters,
  sustained reception, sample loss, CPU usage, and throughput (#7).

Parsed RDS fields, verified FPGA acceleration, and external hardware interfaces
are future milestones. Their completion requires separate implementation and
measurement evidence.

## Custom hardware completion criteria

Stages E/F/G in [the custom hardware plan](custom-hardware.md) separately track
the carrier/interface PCB, RF front-end/receiver PCB, and FPGA/SoC processing PCB.
The existing Phase 1 issues retain their current acceptance criteria.

Each PCB milestone requires a frozen function and interface specification with
measurable limits before fabrication: power and clock/reset needs, sample
formats/rates, sustained throughput, mechanical constraints, measurement setup,
prototype budget, and applicable electrical/RF limits. Parts, CAD tools, and the
numerical limits are open decisions and must be recorded for the chosen design.

Completion requires native design sources, a reviewed schematic/layout and BOM,
a revisioned manufacturing package, an assembled board, bring-up results, and
an integration report against the reference platform. Design reviews or a
fabrication order alone do not complete a physical hardware milestone.

Stage E must demonstrate its selected module and SDR interfaces. Stage F must
measure its agreed RF function and demonstrate reception/capture within that
boundary. Stage G must program or boot the device, verify the required support
circuits, and run a previously verified DSP accelerator. Measurements must state
board revision, build/configuration, setup, duration, limits, and observed errors.
