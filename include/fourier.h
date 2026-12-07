/*
SDR receiver and DSP support

Department of Electrical and Computer Engineering
McMaster University
Ontario, Canada
*/

#ifndef SDR_FOURIER_H
#define SDR_FOURIER_H

// add headers as needed
#include <iostream>
#include <vector>
#include <complex>
#include <cmath>

// declaration of a function prototypes
void DFT(const std::vector<float> &,
	std::vector<std::complex<float>> &);

// Inverse DFT and FFT variants are declared below.

void computeVectorMagnitude(const std::vector<std::complex<float>> &,
	std::vector<float> &);

// provide the prototype to estimate PSD
void estimatePSD(std::vector<float> &freq, std::vector<float> &psd_est, const std::vector<float> &samples, const float Fs);

//////////////////////////////////////////////////////

// added IDFT

void IDFT(const std::vector<std::complex<float>> &, std::vector<std::complex<float>> &);

void FFT_recursive(const std::vector<std::complex<float>> &, std::vector<std::complex<float>> &);

void FFT_improved(const std::vector<std::complex<float>> &, std::vector<std::complex<float>> &, const std::vector<std::complex<float>> &, const unsigned char);

void FFT_optimized(const std::vector<std::complex<float>> &, std::vector<std::complex<float>> &, const std::vector<std::complex<float>> &);

void compute_twiddles(std::vector<std::complex<float>> &);

#endif // SDR_FOURIER_H
