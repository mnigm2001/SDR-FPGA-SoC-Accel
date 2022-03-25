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

// Convolution of y using x and h with state saving
void convolveBlockFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, \
	std::vector<float> &state)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize(x.size(), static_cast<float>(0));

	for (int n=0; n<(int)y.size(); n++){
		for (int k=0; k<(int)h.size(); k++){
			if (n-k >= 0){
				y[n]	+= h[k] * x[n-k]; }									//Using current block audio data i.e. xb for convolution
			else{
				y[n] += h[k] * state[n-k+state.size()]; }					//Using pervious block audio data for convolution
		}
	}

	//Prepare next state
	int k=0;
	for (int i=x.size()-state.size(); i<(int)x.size();i++){
		state[k] = x[i];
		k++;
	}
}


// Convolution and downsampling of y using x and h with state saving
void convolveBlockFFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_decim, const bool printData)
{

	// allocate memory for the output (filtered) data
	//y.clear(); y.resize(ceil(x.size()/static_cast<float>(audio_decim)), static_cast<float>(0));
	y.clear(); y.resize(x.size()/audio_decim, static_cast<float>(0));

	for (int m=0; m<=(int)x.size(); m+=audio_decim){
			for (int n=0; n<(int)h.size(); n++){
				if (m-n >= 0){
					y[m/audio_decim]	+= h[n] * x[m-n];
					//if ( printData ) { std::cerr << "y[" << m/audio_decim << "] = " << "h[" << n << "] * " << "x[" << m-n << "]" << std::endl; }
					//if ( printData && ((printCount < 9) || (printCount > 97)) ) { fprintf( stderr, "X\ty[%d] = h[%d] * x[%d]\t %f = %f * %f \n",m/audio_decim, n, (m-n)/audio_upsamp, y[m/audio_decim], h[n], x[(m-n)/audio_upsamp]);}
				}
				else{
					y[m/audio_decim] += h[n] * state[m-n+state.size()];
					//if ( printData ) { std::cerr << "y[" << m/audio_decim << "] = " << "h[" << n << "] * " << "state[" << m-n+state.size() << "]" << std::endl; }
				}
			}
			//if(printData) { fprintf( stderr, "y = %f \t", y[m/audio_decim]); }
	}

	/*
	if( printData ){
		std::cout << " start state saving" << std::endl;
		std::cout << "x size = " << x.size() << ", state.size() = " << state.size() << ", x.size()-state.size() = " << x.size()-state.size() << std::endl;
	}*/

	//Prepare next state
	int k=0;
	for (int i=x.size()-state.size(); i<(int)x.size();i++){
		state[k] = x[i];
		k++;
	}
}


void convolveBlockUpFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_decim, const unsigned int audio_upsamp, const bool printData)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize((x.size()*audio_upsamp)/audio_decim, static_cast<float>(0));
	//cout << "audio_decim = " << audio_decim << ", audio_upsamp = " << audio_upsamp << endl;
	//cout << "x size = " << x.size() << ", h size = " << h.size() << ", y size = " << y.size() << endl;
	//printRealVector(x);

	int printCount = 0;
	for (int m=0; m<(int)(x.size()*audio_upsamp); m+=audio_decim){

		int phase = (m)%audio_upsamp;
		//if ( printData ) { std::cerr << " phase = " << phase << std::endl; }
		printCount = 0;
		for (int n=phase; n<(int)h.size(); n+=audio_upsamp){

			//if ( printData && ((printCount < 9) || (printCount > 97)) ) { fprintf( stderr, "m = %d\t n = %d \t m-n = %d  \t phase = %d \t\t", m, n, m-n, phase);}

			if ((m-n) >= 0){
				y[m/audio_decim]	+= h[n] * x[(m-n)/audio_upsamp];
				//if ( printData && (phase==0) ) { std::cerr << "y[" << m/audio_decim << "] = " << "h[" << n << "] * " << "x[" << m-n << "]" << std::endl; }
				//if ( printData && ((printCount < 9) || (printCount > 97)) ) { fprintf( stderr, "X\ty[%d] = h[%d] * x[%d]\t %f = %f * %f \n",m/audio_decim, n, (m-n)/audio_upsamp, y[m/audio_decim], h[n], x[(m-n)/audio_upsamp]);}

			}
			else{
				y[m/audio_decim] += h[n] * state[m-n+state.size()];
				//if ( printData && (phase==0) ) { std::cerr << "y[" << m/audio_decim << "] = " << "h[" << n << "] * " << "state[" << m-n+state.size() << "]" << std::endl; }
				//if ( printData && ((printCount < 9) || (printCount > 97))  ) { fprintf( stderr, "STATE\ty[%d] = h[%d] * state[%d]\t %f = %f * %f \n", m/audio_decim, n, m-n+state.size(), y[m/audio_decim], h[n], state[m-n+state.size()] );}
			}
			printCount++;
		}
		//Amplify
		//if ( printData ) { fprintf( stderr, "y_before = %f\t", y[m/audio_decim] );}
		y[m/audio_decim] = y[m/audio_decim] * audio_upsamp;
		//if ( printData ) { fprintf( stderr, "y_amp = %f\n", y[m/audio_decim] );}
	}

	/*
	if( printData ){
		std::cout << " start state saving" << std::endl;
		std::cout << "x size = " << x.size() << ", state.size() = " << state.size() << ", audio_upsamp*x.size() = " << audio_upsamp*x.size() << ", audio_upsamp*x.size()-state.size() = " << audio_upsamp*x.size()-state.size() << std::endl;
	}*/

	//Prepare next state
	int k=146;
	for (int i=audio_upsamp*x.size()-state.size(); i<(int)(audio_upsamp*x.size());i+=audio_upsamp){
		//if( printData) { fprintf(stderr, "k = %d\t i = %d\ti/upsamp = %d\tstate = %f\tx = %f\n", k, i, i/audio_upsamp, state[k], x[i/audio_upsamp]); }
		state[k] = x[i/audio_upsamp];
		k+=audio_upsamp;
	}
	//printRealVector(state);
}

// NO downsampling
void convolveBlockUpWithDownFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_decim, const unsigned int audio_upsamp, bool printData)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize((x.size()*audio_upsamp)/audio_decim, static_cast<float>(0));

	for (int m=0; m<(int)(x.size()*audio_upsamp); m+=audio_decim){
		int phase = (m)%audio_upsamp;

		//Debug variables
		int count = 0;
		bool dotFlag = true;
		int mless = 2500;
		int numbegin = 7;
		int numend = 97;
		//if((phase == 146) && (m<mless)){ fprintf(stderr, " &&&\n");}

			for (int n=phase; n<(int)h.size(); n+=audio_upsamp){

				//if(((count < numbegin) || (count > numend)) && (m<mless)) { fprintf(stderr,  "m = %d\t n = %d  \t m-n = %d  phase = %d \t", m, n, m-n, phase); }
				//else{ if(dotFlag && (m<mless)) {fprintf(stderr, "\t...\n");} dotFlag = false;}

				if ((m-n) >= 0){
					y[m/audio_decim]	+= h[n] * x[(m-n)/audio_upsamp];
					//if(((count < numbegin) || (count > numend)) && (m<mless)) { fprintf(stderr, "X\t y[%d] = h[%d] * x[%d]\t%f = %f * %f\n", m/audio_decim, n, (m-n)/audio_upsamp, y[m/audio_decim], h[n], x[(m-n)/audio_upsamp]); }
					//else{ if(dotFlag && (m<mless)) {fprintf(stderr, "\t...\n");} dotFlag = false;}
				}
				else{
					y[m/audio_decim] += h[n] * state[m-n+state.size()];
					//if(((count < numbegin) || (count > numend)) && (m<mless)) { fprintf(stderr, "STATE\ty[%d] = h[%d] * state[%d]\t%f = %f * %f\n", m/audio_decim, n, m-n+state.size(), y[m/audio_decim], h[n], state[m-n+state.size()]); }
					//else { if(dotFlag && (m<mless)) {fprintf(stderr, "\t...\n");} dotFlag = false;}
				}
				count++;
			}
			//if((m<mless)) { fprintf(stderr, "____________________________________\n"); }
			//Amplify
			y[m/audio_decim] += y[m/audio_decim] * audio_upsamp;
	}

	//printFirstLastN(x, 2, 100, "x");
	//Prepare next state
	//fprintf(stderr, "saved state values = [ ");
	int k=audio_upsamp-1;
	for (int i=audio_upsamp*x.size()-state.size(); i<(int)(audio_upsamp*x.size() - audio_upsamp);i+=audio_upsamp){
		state[k] = x[(i/audio_upsamp )+ 1];
		//fprintf(stderr, "%f, ",state[k]);
		k+=audio_upsamp;
	}
	//fprintf(stderr, "]\n");
}

/*
// Convolution and resampling of y using x and h with state saving
void convolveBlockUpFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_decim, const unsigned int audio_upsamp, const bool printData)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize(x.size()*(audio_upsamp/audio_decim), static_cast<float>(0));

	for (int m=0; m<(int)(x.size()*audio_upsamp); m+=audio_decim){

		int phase = (m/audio_decim)%audio_upsamp;
		//if ( printData ) {std::cerr << "phase = " << phase << std::endl;}

			for (int n=phase; n<(int)h.size(); n+=audio_upsamp){
				if (m-n >= 0){
					y[m/audio_decim]	+= h[n] * x[m-n];
					//if ( printData ) { std::cerr << "y[" << m/audio_decim << "] = " << "h[" << n << "] * " << "x[" << m-n << "]" << std::endl; }
				}
				else{
					y[m/audio_decim] += h[n] * state[m-n+state.size()];
					//if ( printData ) { std::cerr << "y[" << m/audio_decim << "] = " << "h[" << n << "] * " << "state[" << m-n+state.size() << "]" << std::endl; }
				}
			}
			//Amplify
			y[m/audio_decim] = y[m/audio_decim] * audio_upsamp;
	}

	//std::cerr << "x size = " << x.size() << ", h size = " << h.size() << "y _size = " << y.size() << std::endl;

	//Prepare next state
	int k=0;
	for (int i=x.size()-state.size(); i<(int)x.size();i++){
		state[k] = x[i];
		k++;
	}
}
*/

//UP sampling
void upsample (const std::vector<float> &x, std::vector<float> &xu, const int up_rate){
	xu.clear(); xu.resize(x.size()*up_rate, static_cast<float>(0));

	for(int i=0; i<(int)(x.size()*up_rate); i++){
		if((i%up_rate) == 0){
			xu[i] = x[i/up_rate];
		}
		else{
			xu[i] = 0;
		}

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
