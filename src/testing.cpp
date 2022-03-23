#include <iostream>
#include <fstream>
#include <cstring>
#include <vector>
#include <cmath>
#include <algorithm>
using namespace std;

#define PI 3.14159265358979323846

void printRealVector(const std::vector<float> &x)
{
	std::cout << "Printing float vector of size " << x.size() << "\n";
	for (unsigned int i = 0; i < x.size(); i++)
		std::cout << x[i] << " ";
	std::cout << "\n";
}

// assumes data in the raw binary file is in 32-bit float format
void readBinData(const std::string in_fname, std::vector<float> &bin_data)
{
	std::ifstream fdin(in_fname, std::ios::binary);
	if(!fdin) {
		std::cout << "File " << in_fname << " not found ... exiting\n";
		exit(1);
	} else {
		std::cout << "Reading raw binary from \"" << in_fname << "\"\n";
	}
	fdin.seekg(0, std::ios::end);
	const unsigned int num_samples = fdin.tellg() / sizeof(uint8_t);
  cout << num_samples << endl;

	bin_data.resize(num_samples);
	fdin.seekg(0, std::ios::beg);
	fdin.read(reinterpret_cast<char*>(&bin_data[0]), sizeof(uint8_t));
	fdin.close();
}

void downsample(std::vector<float> &output, const std::vector<float> &input, int ds_coeff)
{

  /*
  // allocate memory for the output (filtered) data
  output.clear(); output.resize(ceil(input.size()/static_cast<float> (ds_coeff)), 0.0);
  cout << "input size = " << input.size() << "  output size = " << output.size() << endl;

  int k=0;
  for (unsigned int i=0;i<input.size();i=i+ds_coeff){
    cout << "i= " << i << "  k= " << k << endl;
    cout << "input =" << input[i] << endl;
    output[k] = input[i];
    k++;
  }*/

  output.clear(); output.resize(ceil(input.size()/static_cast<float> (ds_coeff)), 0.0);
  cout << "input size = " << input.size() << "  output size = " << output.size() << endl;
  for(unsigned int i = 0; i < output.size(); i++)
  {
    cout << "i= " << i << endl;
    cout << "input =" << input[i] << endl;
    output[i] = input[i*ds_coeff];
  }
}

void setVec(const std::vector<float> &vec1, std::vector<float> &vec2, int begin, int end, int mode=1){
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

// Convolution of y using x and h with state saving
void convolveBlockFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, const unsigned int audio_decim)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize(x.size()/audio_decim, static_cast<float>(0));
	printRealVector(x);
	cout << "y_size = " << y.size() << "\th_size = " << h.size() << endl;

	for (unsigned int m=0; m<(int)x.size(); m+=audio_decim){

			for (unsigned int n=0; n<(int)h.size(); n++){
				cout << "m =" << m  << "\tn = " << n << "\t" ;
				cout << "m-n = " << m-n << "\tm/audio_decim = " << m/audio_decim << endl;
				if (m-n >= 0){
					y[m/audio_decim]	+= h[n] * x[m-n];
					cout << "y = " << y[m/audio_decim] << "\th = " << h[n] << \
					"\tx = " << x[m-n] << "\n\n";
				}
				else{
					y[m/audio_decim] += h[n] * state[m-n+state.size()];
					cout << "y = " << y[m/audio_decim] << "\th = " << h[n] << \
					"\tstate = " << state[m-n+state.size()] << "\n\n";
				}
			}
	}

	setVec(x, state, x.size()-state.size(), x.size(), 1);
}

// Convolution and downsampling of y using x and h with state saving
void convolveBlockUpFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_decim, const unsigned int audio_upsamp)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize((x.size()*audio_upsamp)/audio_decim, static_cast<float>(0));
	cout << "audio_decim = " << audio_decim << ", audio_upsamp = " << audio_upsamp << endl;
	cout << "x size = " << x.size() << ", h size = " << h.size() << ", y size = " << y.size() << endl;
	printRealVector(x);


	for (int m=0; m<(int)(x.size()*audio_upsamp); m+=audio_decim){
		int phase = (m/audio_decim)%audio_upsamp;
		cout << "phase = " << phase << endl;

			for (int n=phase; n<(int)h.size(); n+=audio_upsamp){

				printf( "m = %d\t n = %d\t m-n = %d  \t phase = %d \t\t", m, n, m-n, phase);

				if ((m-n) >= 0){
					y[m/audio_decim]	+= h[n] * x[(m-n)/audio_upsamp];
					printf("X\ty[%d] = h[%d] * x[%d]\t %f = %f * %f \n",m/audio_decim, n, (m-n)/audio_upsamp, y[m/audio_decim], h[n], x[(m-n)/audio_upsamp]);
				}
				else{
					y[m/audio_decim] += h[n] * state[m-n+state.size()];
					printf("STATE\ty[%d] = h[%d] * state[%d]\t %f = %f * %f \n", m/audio_decim, n, m-n+state.size(), y[m/audio_decim], h[n], state[m-n+state.size()] );
				}
			}
			//Amplify
			//y[m/audio_decim] = y[m/audio_decim] * audio_upsamp;
	}

	//Prepare next state
	int k=0;
	for (int i=x.size()-state.size(); i<(int)x.size();i++){
		state[k] = x[i];
		k++;
	}
}

void upsample (const std::vector<float> &x, std::vector<float> &xu, const int up_rate){
	xu.clear(); xu.resize(x.size()*up_rate, static_cast<float>(0));

	for(int i=0; i<(x.size()*up_rate); i++){
		if((i%up_rate) == 0){
			xu[i] = x[i/up_rate];
			printf("xu[%d] = x[%d] \n",i,i/up_rate);
		}
		else{
			xu[i] = 0;
			printf("xu[%d] = 0 \n", i);
		}

	}
}

int main() {

		int audio_upsamp = 3;
		int audio_decim = 4;
		int audio_taps = audio_upsamp * 17;

		int block_size = 36;

		//std::vector<float> x = {8.0, 13.0, 9.0, 5.0, 2.0, 17.0, 28.0, 4.0, 14.0, 5.0, 12.0, 5.0, 62.0, 62.0, 72.0 ,234.0 ,234.0, 5.0, 12.0 ,21.0};
		std::vector<float> x(72);
		std::generate(x.begin(), x.end(), std::rand);
		std::vector<float> h;
		impulseResponseLPF(240000, 16000, audio_taps, h);

		std::vector<float> y;
		std::vector<float> state;
		state.resize(h.size()-1, 0.0);
		convolveBlockUpFIR(y, x, h, state, audio_decim, audio_upsamp);

		cout << " predicted y size = " << x.size()/audio_decim << endl;
		cout << "y size = " << y.size() << endl;
		printRealVector(y);


		/*
		//UP sameple only
		int up_rate = 3;
		std::vector<float> x = {8.0, 13.0, 9.0, 5.0, 2.0, 17.0, 28.0, 4.0, 14.0, 5.0, 12.0, 5.0, 62.0, 62.0, 72.0 ,234.0 ,234.0, 5.0, 12.0 ,21.0};
		std::vector<float> xu;
		upsample (x, xu, up_rate);*/



}
