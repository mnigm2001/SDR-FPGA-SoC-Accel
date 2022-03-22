/*
Comp Eng 3DY4 (Computer Systems Integration Project)

Department of Electrical and Computer Engineering
McMaster University
Ontario, Canada
*/

#ifndef DY4_FILTER_H
#define DY4_FILTER_H

// add headers as needed
#include <iostream>
#include <vector>
#include <cmath>

// declaration of a function prototypes
void impulseResponseLPF(float, float, unsigned short int, std::vector<float> &);

void convolveFIR(std::vector<float> &, const std::vector<float> &, const std::vector<float> &);

void convolveBlockFIR(std::vector<float> &, const std::vector<float> &, const std::vector<float> &, \
  std::vector<float> &);

void convolveBlockFFIR(std::vector<float> &, const std::vector<float> &, const std::vector<float> &,\
  std::vector<float> &, const unsigned int, const bool);
/*
void convolveBlockTFIR(std::vector<float> &, const std::vector<float> &, const std::vector<float> &,\
  std::vector<float> &, const unsigned int, const unsigned int, const bool);*/

void convolveBlockUpFIR(std::vector<float> &, const std::vector<float> &, const std::vector<float> &, std::vector<float> &, \
	const unsigned int, const unsigned int,  const bool);

void upsample (const std::vector<float> &, std::vector<float> &, const int);

void downsample(std::vector<float> &, const std::vector<float> &, const unsigned short int);

void fmDemod(std::vector<float> &, const std::vector<float> &, const std::vector<float> &, float &, float &);

void setVec(const std::vector<float> &, std::vector<float> &, int , int , int mode=1);



#endif // DY4_FILTER_H
