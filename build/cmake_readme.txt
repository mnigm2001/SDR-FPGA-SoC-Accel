
CMake build notes
=================

Requirements: CMake >= 3.14, a C++11 compiler, and platform thread support.
Run configure/build commands from the repository root. Use separate build
directories for receiver-only and test-enabled configurations.

Receiver only (no GoogleTest installation or download required):

    cmake -S . -B build/receiver -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
    cmake --build build/receiver --parallel

The receiver executable is build/receiver/project.

Receiver, Fourier, and FIR decimator tests:

    cmake -S . -B build/tests -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/tests --parallel
    ctest --test-dir build/tests --output-on-failure

With CMake < 3.20, run ctest --output-on-failure from inside build/tests;
those versions do not support ctest --test-dir.

BUILD_TESTING defaults to ON. CMake first looks for an installed GoogleTest
CMake package. If it cannot find one, it downloads the original pinned commit:
609281088cfefc76f9d0ce82e1ff6c30cc3591e5.

Offline tests with an installed GoogleTest package:

    cmake -S . -B build/tests -DBUILD_TESTING=ON -DCMAKE_PREFIX_PATH=/path/to/prefix

Use the installation prefix containing lib/cmake/GTest/GTestConfig.cmake (the
library directory can vary by platform). Alternatively, set GTest_DIR directly
to the directory containing GTestConfig.cmake.

Offline tests with an existing GoogleTest source checkout:

    cmake -S . -B build/tests -DBUILD_TESTING=ON -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=/absolute/path/to/googletest
    cmake --build build/tests --parallel
    ctest --test-dir build/tests --output-on-failure

The source path is the GoogleTest repository root, containing CMakeLists.txt
and googletest/. Use the pinned commit above to reproduce the fallback version.
When an installed package is found, it takes precedence over the source path.
To explicitly test the source path, add -DCMAKE_DISABLE_FIND_PACKAGE_GTest=ON.

Targets and source ownership:

- sdr_dsp: shared static library containing filter.cpp, fourier.cpp,
  genfunc.cpp, iofunc.cpp, and logfunc.cpp; exports include/ to its consumers.
- project: receiver entry point src/project.cpp, linked to sdr_dsp and
  Threads::Threads.
- test_fourier (BUILD_TESTING=ON): only test/fft_unittest.cpp and
  test/idft_unittest.cpp, linked to sdr_dsp, GTest::gtest_main, and
  Threads::Threads. GoogleTest discovery registers individual cases with CTest.
- test_filter (BUILD_TESTING=ON): test/filter_unittest.cpp, using the same
  libraries. Exercises FIR bounds, history, empty input, invalid arguments,
  and checked-in exact-reference vectors from data/fir_decimator_vectors.txt.
- fir_vectors_current (when Python 3 is found): checks committed vectors against
  model/generate_fir_vectors.py without modifying them. No third-party Python
  packages are required. The C++ vector test does not require Python.

Source lists are explicit. Adding a file to src/ or test/ does not add it to a
target automatically. Update CMakeLists.txt when adding production code/tests.
The standalone experiments src/testing.cpp, src/threadMonoOnly.cpp, and
test/threadTestingSTDQEX1.cpp each contain main() and are excluded.

FIR tests only:

    ctest --test-dir build/tests -R '^FIRDecimator[.]' --output-on-failure

AddressSanitizer and UndefinedBehaviorSanitizer (GCC or Clang on Linux):

    cmake -S . -B build/sanitized -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
    cmake --build build/sanitized --parallel
    ctest --test-dir build/sanitized -R '^FIRDecimator[.]' --output-on-failure

For an offline build, add either of the GoogleTest options described above.
The include/ and data/ paths are attached to targets, so tests run from the
build directory without copying fixtures or changing the working directory.

For fixture regeneration, format, and provenance, see model/README.md and
data/README.md. See doc/README.md for the scope of the current verification.
Stream shutdown, PCM output, and end-to-end receiver regressions remain separate
Phase 1 work; passing these block tests does not establish live reception.

Custom PCB milestones E/F/G are planned in doc/custom-hardware.md, with source
locations described in hw/README.md. CMake currently builds software only.
Hardware CAD, electrical/layout checks, simulation, synthesis, and programming
commands will be added when their toolchains and board boundaries are selected.

