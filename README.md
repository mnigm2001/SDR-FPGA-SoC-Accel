
# SDR FPGA/SoC Acceleration (FM Mono/Stereo + RDS)

An FM receiver in **C++**, with **Python DSP models**, being restored as a
reproducible software baseline for future **FPGA/SoC acceleration**. The receiver
includes mono/stereo processing and exploratory RDS models. Current
work repairs the build and verifies the streaming FIR decimator; RTL/HLS
accelerators and hardware interfaces are planned.

---

## Project goals
- Keep an end-to-end receiver working at every stage
- Add **measurable** acceleration (throughput, latency, CPU offload)
- Practice industry skills: **DSP, RTL/HLS, AXI/DMA, timing/CDC, SystemVerilog verification, system integration**

---

## Roadmap (high level)

### Stage A — Reproduce baseline on Raspberry Pi
- Rebuild and run the receiver end-to-end
- Verify RTL-SDR health (`rtl_test`) and basic RF capture

### Stage B — Finish the “full RDS” milestone
- Complete RDS chain: carrier recovery → demod → timing recovery → frame sync → parsed fields  
- Targets: PS name, RadioText, time/date (as available)

### Stage C — Hardware acceleration (hero blocks, easy → hard)
- **Hero A (easiest):** FIR/decimation or polyphase resampler (streaming)
- **Hero B (medium):** FFT / waterfall / spectral features
- **Hero C (hardest):** RDS helpers (demod + timing recovery + frame sync acceleration)

### Stage D — Real interface demo (easy → hard)
- Simple link (UART/SPI-style bursts)
- Ethernet control/streaming
- PCIe DMA (stretch)

---

## Repo layout
- `src/`, `include/`: C++ receiver and DSP implementation
- `test/`: Fourier tests and FIR decimator contract/reference regressions
- `model/`: legacy Python receiver models and an exact FIR reference generator
- `data/`: small generated FIR vectors and legacy plotting/debugging files
- `doc/`: architecture, operating requirements, and validation guide
- `build/cmake_readme.txt`: build, test, and sanitizer instructions

The proposed acceleration layout (`sw/`, `hw/`, `dv/`, `docs/`) is a future
reorganization. There are no RTL/HLS accelerators in the current tree.

---

## Quick start (Raspberry Pi + RTL-SDR)
1. Update/upgrade packages
2. Plug in RTL-SDR and confirm it enumerates (`lsusb`)
3. Blacklist the default kernel driver if needed
4. Install `rtl-sdr` and run `rtl_test`
5. Build and run the receiver

### Build the imported receiver

Requirements: CMake 3.14 or newer, a C++11 compiler, and platform thread support.
Run these commands from the repository root to build only the receiver without
downloading test dependencies:

```sh
cmake -S . -B build/receiver -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/receiver --parallel
```

The executable is `build/receiver/project`. To build and run the existing Fourier
unit tests as well:

```sh
cmake -S . -B build/tests -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/tests --parallel
ctest --test-dir build/tests --output-on-failure
```

This also runs the FIR decimator tests, including committed vectors generated
by an independent Python reference. Python 3, when available at configure time,
adds a fixture freshness check. Regenerate or check those vectors explicitly:

```sh
python3 model/generate_fir_vectors.py
python3 model/generate_fir_vectors.py --check
```

For CMake versions older than 3.20, run `ctest --output-on-failure` from inside
`build/tests` instead of using `--test-dir`.

Testing is enabled by default. CMake uses an installed GoogleTest CMake package
when available; otherwise it downloads the pinned GoogleTest source. Offline
test builds can use an installed package via `-DCMAKE_PREFIX_PATH=/path/to/prefix`
or an existing source checkout via
`-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=/absolute/path/to/googletest`.
See [the build notes](build/cmake_readme.txt) for target details and offline commands.

The FIR repair addresses the bounds and streaming contract tracked in
[#2](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/issues/2). End-to-end audio
output and normal EOF handling remain separate work in
[#3](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/issues/3) and
[#4](https://github.com/mnigm2001/SDR-FPGA-SoC-Accel/issues/4).
See [the documentation index](doc/README.md) for architecture, operating modes,
validation scope, and current limitations.

---

## Key architecture notes
- DSP is organized as a streaming block pipeline from IQ input to audio/RDS outputs
- Threading plan: RF front-end thread + audio thread + RDS thread (optionally split RDS further)
- Hardware blocks target clear boundaries with golden-model equivalence tests

---

## Planned milestones
- Baseline FM mono working
- Stereo path working
- RDS: bitstream + frame sync + parsed fields
- Hero A accelerated + verified vs golden
- Hero B accelerated + live waterfall demo
- Hero C accelerated + robust RDS decode
- Ethernet demo
- PCIe demo (stretch)

---

## License
No repository-wide license has been declared. Existing copyright notices are
retained; see [contributor attribution](NOTICE.md).

## Status
Software baseline restoration is in progress. Receiver-only and test-enabled
builds are supported; FIR checks exercise aligned blocks, chronological history,
empty input, and rejection without state mutation. These checks establish a DSP
block baseline, not a new live-radio or FPGA demonstration.


## Source history and contributors

This project builds on a receiver developed by multiple contributors. See
[NOTICE.md](NOTICE.md) for their attribution and source provenance. Original
commit IDs, authors, timestamps, and ancestry are preserved, including the
`legacy/main`, `legacy/stereotesting`, and `legacy/synctesting` branch tips.
The current directory layout is retained while the acceleration layout evolves.
