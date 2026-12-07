/*
SDR receiver and DSP support

Department of Electrical and Computer Engineering
McMaster University
Ontario, Canada
*/

#ifndef SDR_GENFUNC_H
#define SDR_GENFUNC_H

// add headers as needed
#include <iostream>
#include <vector>
#include <complex>

// declaration of a function prototypes
void generateSin(std::vector<float> &, std::vector<float> &, float, \
	float, float, float, float);

void addSin(const std::vector<std::vector<float>> &, std::vector<float> &);

void generateRandomSamples(std::vector<float> &, unsigned int, \
	unsigned short int, unsigned char);

#endif // SDR_GENFUNC_H
