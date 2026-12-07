cmake_minimum_required(VERSION 3.14)
project(sdr_receiver LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(sdr_dsp STATIC
  src/filter.cpp
  src/fourier.cpp
  src/genfunc.cpp
  src/iofunc.cpp
  src/logfunc.cpp
)
target_include_directories(sdr_dsp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_executable(project src/project.cpp)
target_link_libraries(project PRIVATE sdr_dsp Threads::Threads)

# The standalone experiments in src/ and test/ have their own main() functions.
# Keep production and test source lists explicit so they cannot enter these targets.
include(CTest)
if(BUILD_TESTING)
  find_package(GTest CONFIG QUIET)
  if(NOT TARGET GTest::gtest_main)
    include(FetchContent)
    set(BUILD_GMOCK OFF CACHE BOOL "Build GoogleMock")
    set(INSTALL_GTEST OFF CACHE BOOL "Install GoogleTest")
    FetchContent_Declare(
      googletest
      URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip
    )
    FetchContent_MakeAvailable(googletest)
    # The pinned GoogleTest source predates its namespaced build-tree targets.
    if(NOT TARGET GTest::gtest_main)
      add_library(GTest::gtest_main ALIAS gtest_main)
    endif()
  endif()

  add_executable(test_fourier
    test/fft_unittest.cpp
    test/idft_unittest.cpp
  )
  target_link_libraries(test_fourier PRIVATE sdr_dsp GTest::gtest_main Threads::Threads)

  include(GoogleTest)
  gtest_discover_tests(test_fourier)
endif()
