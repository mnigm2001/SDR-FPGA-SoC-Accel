/*
SDR receiver and DSP support

Department of Electrical and Computer Engineering
McMaster University
Ontario, Canada
*/

#ifndef SDR_CONFIG_H
#define SDR_CONFIG_H

//Libraries for project.cpp
#include <cstring>
#include <algorithm>
#include <chrono>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>

// some general and reusable stuff
// our beloved PI constant
#define PI 3.14159265358979323846

// Default transform length shared by Fourier implementations and tests.
#define NFFT 512

// Queue size for our program
#define QUEUE_ELEMS 6

#endif // SDR_CONFIG_H
