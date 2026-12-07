
CMake build notes
=================

Requirements: CMake >= 3.14, a C++11 compiler, and platform thread support.
Run configure/build commands from the repository root. Use separate build
directories for receiver-only and test-enabled configurations.

Receiver only (no GoogleTest installation or download required):

    cmake -S . -B build/receiver -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
    cmake --build build/receiver --parallel

The receiver executable is build/receiver/project.

Receiver and Fourier unit tests:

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

Source lists are explicit. Adding a file to src/ or test/ does not add it to a
target automatically. Update CMakeLists.txt when adding production code/tests.
The standalone experiments src/testing.cpp, src/threadMonoOnly.cpp, and
test/threadTestingSTDQEX1.cpp each contain main() and are excluded.

These commands verify the build and existing Fourier suite. FIR safety,
stream shutdown, PCM output, and stronger regression assertions are separate
Phase 1 issues; a successful build alone does not establish live reception.

