/*
Comp Eng 3DY4 (Computer Systems Integration Project)

Department of Electrical and Computer Engineering
McMaster University
Ontario, Canada
*/

#include "dy4.h"
#include "filter.h"
#include "iofunc.h"

// function to compute the impulse response "h" based on the sinc function
void impulseResponseLPF(float Fs, float Fc, unsigned short int num_taps, std::vector<float> &h)
{
  // allocate memory for the impulse response
	h.clear(); h.resize(num_taps, 0.0);

	float NormFc = Fc/(Fs/2);
	for (int i=0; i<num_taps; i++){
		if (i==(num_taps-1)/2){	h[i] = NormFc;}
		else{ h[i] = NormFc * ((std::sin(PI*NormFc*(i-(num_taps-1)/2)))/(PI*NormFc*(i-(num_taps-1)/2)));}
		h[i] *= std::pow(std::sin(i*PI/num_taps),2);
	}
}

// function to compute the filtered output "y" by doing the convolution
// of the input data "x" with the impulse response "h"
void convolveFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h)
{
  // allocate memory for the output (filtered) data
	y.clear(); y.resize(x.size()+h.size()-1, 0.0);

	for (unsigned int m=0; m<y.size(); m++){
		for (unsigned int n=0; n<h.size(); n++){
			if ((m-n >= 0)&&(m-n < x.size())){
				y[m]	+= h[n]*x[m-n];
			}
		}
	}
}


// Convolution and downsampling of y using x and h with state saving
void convolveBlockFFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, const unsigned int audio_decim)
{
	//std::cout << "IN CONVOLVE" << std::endl;
	//std::cout << "h size = " << x.size() << std::endl;
	//std::cout << "x size = " << h.size() << std::endl;
	//std::cout << "state size = " << state.size() << std::endl;
	//std::cout << "audio_decim = " << audio_decim << std::endl;

	// allocate memory for the output (filtered) data
	y.clear(); y.resize(x.size()/audio_decim, static_cast<float>(0));
	//std::cout << "y size = " << y.size() << std::endl;

	for (int m=0; m<x.size(); m+=audio_decim){
			for (int n=0; n<h.size(); n++){

				//std::cout << "m =" << m  << "\tn = " << n << "\t" ;
				//std::cout << "m-n = " << m-n << "\tm/audio_decim = " << m/audio_decim << std::endl;

				if (m-n >= 0){
					//std::cout << "USING x"  << std::endl;
					y[m/audio_decim]	+= h[n] * x[m-n];
				}
				else{
					//std::cout << "USING STATE" << std::endl;
					y[m/audio_decim] += h[n] * state[m-n+state.size()];
				}

			}
	}

	//Prepare next state
	int k=0;
	for (int i=x.size()-state.size(); i<x.size();i++){
		state[k] = x[i];
		k++;
	}
}

/*
#This function computes the convolution for a given block of data
def lpBlockFilter(h, x, state):
	y = np.zeros(len(x))
	for n in range(len(y)):
		for k in range(len(h)):
			if n-k >= 0:									#Using current block audio data i.e. xb for convolution
				y[n] += h[k] * x[n-k]
			else:
				y[n] += h[k] * state[n-k+len(state)]		#Using pervious block audio data for convolution
	#Prepare state for next block
	state = x[len(x)-len(state):len(x)]
	return y, state
*/

// Convolution of y using x and h with state saving
void convolveBlockFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, \
	std::vector<float> &state, bool printData)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize(x.size(), static_cast<float>(0));
	if(printData){
		printFirstLast(x, "x");
		printFirstLast(h, "h");
	}

	for (int n=0; n<y.size(); n++){
		for (int k=0; k<h.size(); k++){

			if (printData && (n==0) && (k<10))
				std::cout << "n =" << n  << "\tk = " << k << "\tn-k = " << n-k << std::endl;

			if (n-k >= 0){
				y[n]	+= h[k] * x[n-k];
				if (printData && (n==0) && (k<10))
				std::cout << "X\ty = " << y[n] << "\th = " << h[k] <<	"\tx = " << x[n-k] << "\n\n";
			}									//Using current block audio data i.e. xb for convolution
			else{
				y[n] += h[k] * state[n-k+state.size()];
				if (printData && (n==0) && (k<10))
					std::cout << "STATE\ty = " << y[n] << "\th = " << h[k] << "\tstate = " << state[n-k+state.size()] << "\n\n";
			}					//Using pervious block audio data for convolution
		}
	}

	//Prepare next state
	int k=0;
	for (int i=x.size()-state.size(); i<x.size();i++){
		state[k] = x[i];
		k++;
	}
}

// Function to downsample a vector by a factor ds_coeff
void downsample(std::vector<float> &output, const std::vector<float> &input, const unsigned short int ds_coeff)
{
  // allocate memory for the output
	output.clear(); output.resize(ceil(input.size()/static_cast<float> (ds_coeff)), 0.0);

  for(unsigned int i = 0; i < output.size(); i++)
  {
    output[i] = input[i*ds_coeff];
  }
}


// fm demodulation function
void fmDemod(std::vector<float> &fm_demod, const std::vector<float> &I, const std::vector<float> &Q, float &prev_i, float &prev_q)
{
	// allocate memory for the output
	fm_demod.clear(); fm_demod.resize(I.size(), static_cast<float>(0));

	for (unsigned int k=0; k<I.size(); k++){
		if (I[k]*I[k]+Q[k]*Q[k]==0){
			fm_demod[k]=0;
		}else if(k!=0){
			fm_demod[k]=(I[k]*(Q[k]-Q[k-1])-Q[k]*(I[k]-I[k-1]))/(I[k]*I[k]+Q[k]*Q[k]);
		}else if(k==0){
			fm_demod[k]=(I[k]*(Q[k]-prev_q)-Q[k]*(I[k]-prev_i))/(I[k]*I[k]+Q[k]*Q[k]);
		}
	}

	//Prepare next state
	prev_i=I.back();
	prev_q=Q.back();
}

//Function to append sections of data from vector to another
//The second vector start index is set to zero for mode 1, and the start index of first is zero for mode 2
void setVec(const std::vector<float> &vec1, std::vector<float> &vec2, int begin, int end, unsigned short int mode)
{
	if(mode == 1){
		int k=0;
		for (int i=begin; i<end;i++){
			vec2[k] = vec1[i];
			k++;
		}
	}
	else if(mode == 2){
		int k=0;
		for (int i=begin; i<end;i++){
			vec2[i] = vec1[k];
			k++;
		}
	}
}
