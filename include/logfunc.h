/*
SDR receiver and DSP support

Department of Electrical and Computer Engineering
McMaster University
Ontario, Canada
*/

#ifndef SDR_LOGFUNC_H
#define SDR_LOGFUNC_H

// add headers as needed
#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>

void genIndexVector(std::vector<float> &, \
  const int);

void logVector(const std::string, \
  const std::vector<float> &, \
  const std::vector<float> &);

#endif // SDR_LOGFUNC_H
