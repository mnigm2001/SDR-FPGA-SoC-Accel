#include <iostream>
#include <fstream>
#include <cstring>
#include <vector>
#include <cmath>
#include <algorithm>
#include <limits>
#include <random>
using namespace std;



#define PI 3.14159265358979323846

void printRealVector(const std::vector<int> &x)
{
	std::cout << "Printing int vector of size " << x.size() << "\n";
	for (unsigned int i = 0; i < x.size(); i++)
		std::cout << x[i] << " ";
	std::cout << "\n";
}

void printRealVectorFloat(const std::vector<float> &x)
{
	std::cout << "Printing float vector of size " << x.size() << "\n";
	for (unsigned int i = 0; i < x.size(); i++)
		std::cout << x[i] << " ";
	std::cout << "\n";
}

// This function prints last n values in a vector
void printLastN(const std::vector<float> &vector, const unsigned int N, const char* vector_name){

	if(vector.size() > N){
		std::cout << vector_name << " = [ ... , ";
		for (unsigned int i=vector.size()-N; i<vector.size()-1; i++){
			std::cout << vector[i] << ", ";
		}
		std::cout << vector[vector.size()-1] << " ]" << std::endl;
	}
	else { std::cout << "Vector size < N" << std::endl; }
}

void printFirstLast(const std::vector<int> &vector, const unsigned int firstN, const unsigned int lastN, const char* vector_name){

		std::cout << vector_name << " = [ ";
		for(unsigned int i=0; i<firstN; i++){
			std::cout << vector[i] << ", ";
		}
		std::cout << " ... , ";
		for (unsigned int i=vector.size()-lastN; i<vector.size()-1; i++){
			std::cout << vector[i] << ", ";
		}
		std::cout << vector[vector.size()-1] << " ]" << std::endl;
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
	//printRealVector(x);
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
	//printRealVector(x);


	for (int m=0; m<(int)(x.size()*audio_upsamp); m+=audio_decim){
		int phase = (m/audio_decim)%audio_upsamp;
		//cout << "phase = " << phase << endl;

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

	cout << " start state saving" << endl;
	cout << "x size = " << x.size() << ", state.size() = " << state.size() << ", x.size()-state.size() = " << x.size()-state.size() << endl;
	//Prepare next state
	/*
	int k=0;
	for (int i=x.size()-state.size(); i<(int)x.size();i++){
		state[k] = x[i];
		k++;
	}*/
	int k=146;
	for (int i=audio_upsamp*x.size()-state.size(); i<(int)(audio_upsamp*x.size());i+=audio_upsamp){
		fprintf(stdout, "k = %d\t i = %d\ti/upsamp = %d\tstate = %f\tx = %f\n", k, i, i/audio_upsamp, state[k], x[i/audio_upsamp]);
		state[k] = x[i/audio_upsamp];
		k+=audio_upsamp;
	}
}

void upsample (const std::vector<float> &x, std::vector<float> &xu, const int up_rate){
	xu.clear(); xu.resize(x.size()*up_rate, static_cast<float>(0));

	for(int i=0; i<(x.size()*up_rate); i++){
		if((i%up_rate) == 0){
			xu[i] = x[i/up_rate];
			//printf("xu[%d] = x[%d] \n",i,i/up_rate);
		}
		else{
			xu[i] = 0;
			//printf("xu[%d] = 0 \n", i);
		}

	}
}

// Convolution and downsampling of y using x and h with state saving
void convolveBlockTestFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_decim, const unsigned int audio_upsamp)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize(x.size(), static_cast<float>(0));

	for (int m=0; m<=(int)x.size(); m+=audio_decim){
		int phase = (m/audio_decim)%audio_upsamp;
		int count = 0;
			for (int n=phase; n<(int)h.size(); n+=audio_upsamp){
				if((count < 9) || (count > 98)) { printf( "m = %d\t n = %d   \t m-n = %d  \t phase = %d \t\t", m, n, m-n, phase); }

				if ((m-n) >= 0){
					//y[m/audio_decim]	+= h[n] * x[m-n];
					if((count < 9) || (count > 98)) { printf("X\ty[%d] = h[%d] * x[%d]\ty[%d] = h[%d] * x[%d]\n", m, n, m-n, m/audio_decim, n, (m-n)/audio_upsamp); }
				}
				else{
					//y[m/audio_decim] += h[n] * state[m-n+state.size()];
					if((count < 9) || (count > 98)) { printf("STATE\ty[%d] = h[%d] * state[%d]\n", m/audio_decim, n, m-n+state.size()); }
				}
				count++;
			}
			printf("____________________________________\n");
	}

	//Prepare next state
	/*
	int k=0;
	for (int i=x.size()-state.size(); i<(int)x.size();i++){
		state[k] = x[i];
		k++;
	}*/
}

// Attempt at making m=800 start index be 1 - FAIL
void convolveBlockTest2FIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_decim, const unsigned int audio_upsamp)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize(x.size(), static_cast<float>(0));

	for (int m=0; m<=(int)x.size(); m+=audio_decim){
		int phase = (m/audio_decim)%audio_upsamp;
		int count = 0;

		for (int n=0; n<(int)h.size()/audio_upsamp; n++){
			//if((count < 9) || (count > 98)) { printf( "m = %d\t n = %d   \t m-n = %d  \t phase = %d \t\t", m, n, m-n, phase); }
			printf( "m = %d\t n = %d   \t m-n = %d  \t m/audio_decim-n = %d \t upsamp*n = %d\t m-upsamp*n = %d \t phase = %d \t\t", m, n, m-n, m/audio_decim-n, audio_upsamp*n, m-audio_upsamp*n, phase);
			if ((m/audio_decim-n) >= 0){
				//if((count < 9) || (count > 98)) { printf("X\ty[%d] = h[%d] * x[%d]\ty[%d] = h[%d] * x[%d]\n", m, n, m-n, m/audio_decim, n, (m-n)/audio_upsamp); }
				printf("X\ty[%d] = h[%d] * x[%d]\n", m/audio_decim, audio_upsamp*n+phase, m/audio_decim-n);
			}
			else{
				//if((count < 9) || (count > 98)) { printf("STATE\ty[%d] = h[%d] * state[%d]\n", m/audio_decim, n, m-n+state.size()); }
				printf("STATE\ty[%d] = h[%d] * state[%d]\n", m/audio_decim, n, state.size()-((n-phase)*audio_upsamp));
			}
			count++;
		}
		printf("____________________________________\n");
	}

	//Prepare next state
	/*
	int k=0;
	for (int i=x.size()-state.size(); i<(int)x.size();i++){
		state[k] = x[i];
		k++;
	}*/
}

// NO downsampling
void convolveBlockUpsampleFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_upsamp)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize((x.size()*audio_upsamp), static_cast<float>(0));

	for (int m=0; m<(int)(x.size()*audio_upsamp); m++){
		int phase = m%audio_upsamp;
		int count = 0;
		bool dotFlag = true;
		if((phase == 146) && (m<2000)){ printf(" &&&\n");}
			for (int n=phase; n<(int)h.size(); n+=audio_upsamp){

				if(((count < 10) || (count > 95)) && (m<2000)) { printf( "m = %d\t n = %d\t m-n = %d  \t phase = %d \t\t", m, n, m-n, phase); }
				else{ if(dotFlag && (m<2000)) {printf("\t...\n");} dotFlag = false;}

				if ((m-n) >= 0){
					//y[m]	+= h[n] * x[(m-n)/audio_upsamp];
					if(((count < 10) || (count > 95)) && (m<2000)) { printf("X\ty[%d] = h[%d] * x[%d]\n",m, n, m-n); }
					else{ if(dotFlag && (m<2000)) {printf("\t...\n");} dotFlag = false;}
				}
				else{
					//y[m] += h[n] * state[m-n+state.size()];
					if(((count < 10) || (count > 95)) && (m<2000)) { printf("STATE\ty[%d] = h[%d] * state[%d]\n", m, n, m-n+state.size()); }
					else { if(dotFlag && (m<2000)) {printf("\t...\n");} dotFlag = false;}
				}
				count++;
			}
			if(m<2000) { printf("____________________________________\n"); }
			//Amplify
	}
	//Prepare next state
}


// NO downsampling
void convolveBlockUpWithDownFIR(std::vector<float> &y, const std::vector<float> &x, const std::vector<float> &h, std::vector<float> &state, \
	const unsigned int audio_decim, const unsigned int audio_upsamp, std::vector<int> &hUsed, std::vector<int> &stateUsed)
{
	// allocate memory for the output (filtered) data
	y.clear(); y.resize((x.size()*audio_upsamp)/audio_decim, static_cast<float>(0));

	for (int m=0; m<(int)(x.size()*audio_upsamp); m+=audio_decim){
		int phase = (m)%audio_upsamp;

		int count = 0;
		bool dotFlag = true;
		int mless = 1600;
		int numbegin = 10;
		int numend = 94;

		//if((phase == 146) && (m<2000)){ printf(" &&&\n");}
			for (int n=phase; n<(int)h.size(); n+=audio_upsamp){

				if(((count < numbegin) || (count > numend)) && (m<mless)) { printf( "m = %d\t n = %d\t  m-n = %d\t phase = %d \t", m, n, m-n, phase); }
				else{ if(dotFlag && (m<mless)) {printf("\t...\n");} dotFlag = false;}

				if ((m-n) >= 0){
					y[m/audio_decim]	+= h[n] * x[(m-n)/audio_upsamp];
					if(((count < numbegin) || (count > numend)) && (m<mless)) { printf("X\ty[%d] = h[%d] * x[%d]\t y[%d] = h[%d] * x[%d]\t%f = %f * %f\n",m, n, (m-n), m/audio_decim, n, (m-n)/audio_upsamp, y[m/audio_decim], h[n], x[(m-n)/audio_upsamp]); }
					else{ if(dotFlag && (m<mless)) {printf("\t...\n");} dotFlag = false;}
				}
				else{
					y[m/audio_decim] += h[n] * state[m-n+state.size()];
					if(((count < numbegin) || (count > numend)) && (m<mless)) { printf("STATE\ty[%d] = h[%d] * state[%d]\t%f = %f * %f\n", m/audio_decim, n, m-n+state.size(), y[m/audio_decim], h[n], state[m-n+state.size()]); }
					else { if(dotFlag && (m<mless)) {printf("\t...\n");} dotFlag = false;}
					stateUsed.push_back(m-n+state.size());
				}
				hUsed.push_back(n);
				count++;
			}
			if(((count < numbegin) || (count > numend)) && (m<mless)) { printf("y = %f\n",y[m/audio_decim]); }
			if((m<mless)) { printf("____________________________________\n"); }

			//Amplify
			y[m/audio_decim] += y[m/audio_decim] * audio_upsamp;
	}

	//Prepare next state
	printf("saved state values = [ ");
	int k=audio_upsamp-1;
	for (int i=audio_upsamp*x.size()-state.size(); i<(int)(audio_upsamp*x.size() - audio_upsamp);i+=audio_upsamp){
		//fprintf(stdout, "k = %d\t i = %d\ti/upsamp+1 = %d\tstate = %f\tx = %f\n", k, i, i/audio_upsamp + 1, state[k], x[i/audio_upsamp + 1]);
		state[k] = x[(i/audio_upsamp )+ 1];
		printf("%f, ",state[k]);
		k+=audio_upsamp;
	}
	printf("]\n");
}

static std::vector<int> generate_data(size_t size, int min, int max)
{
    using value_type = int;
    // We use static in order to instantiate the random engine
    // and the distribution once only.
    // It may provoke some thread-safety issues.
    static std::uniform_int_distribution<value_type> distribution(
        min,
        max);
    static std::default_random_engine generator;

    std::vector<value_type> data(size);
    std::generate(data.begin(), data.end(), []() { return distribution(generator); });
    return data;
}

int main() {

		/*
		int audio_upsamp = 147;
		int audio_decim = 800;
		int audio_taps = audio_upsamp * 101;


		//std::vector<float> x = {8.0, 13.0, 9.0, 5.0, 2.0, 17.0, 28.0, 4.0, 14.0, 5.0, 12.0, 5.0, 62.0, 62.0, 72.0 ,234.0 ,234.0, 5.0, 12.0 ,21.0};
		std::vector<float> x(5600);
		std::generate(x.begin(), x.end(), std::rand);
		std::vector<float> h;
		impulseResponseLPF(240000, 16000, audio_taps, h);

		std::vector<float> y;
		std::vector<float> state;
		state.resize(h.size()-1, 0.0);
		convolveBlockUpFIR(y, x, h, state, audio_decim, audio_upsamp);

		cout << " predicted y size = " << x.size()/audio_decim << endl;
		cout << "y size = " << y.size() << endl;
		//printRealVector(y);*/

		//!!!!!!!!!!!!!!!!!!!!!!1111


		//MODE2 TEST
		int audio_upsamp = 147;
		int audio_decim = 800;
		int audio_taps = audio_upsamp * 101;

		std::vector<int> x_gen = generate_data(5600, -100, 100);
		printFirstLast(x_gen, 3, 100, "x");
		std::vector<float> x(x_gen.begin(), x_gen.end());
		std::vector<float> h;
		impulseResponseLPF(240000, 16000, audio_taps, h);

		/*
		//SLIDES TEST
		int audio_upsamp = 3;
		int audio_decim = 4;
		int num_taps = 17;
		int audio_taps = audio_upsamp * num_taps;

		std::vector<int> x_gen = generate_data(36, -100, 100);
		printRealVector(x_gen);
		std::vector<float> x(x_gen.begin(), x_gen.end());
		std::vector<float> h;
		impulseResponseLPF(240000, 16000, audio_taps, h);*/

		std::vector<float> y;
		std::vector<float> state;
		std::vector<int> hUsed, stateUsed;
		state.resize(h.size()-1, 0.0);

		convolveBlockUpWithDownFIR(y, x, h, state, audio_decim, audio_upsamp, hUsed, stateUsed);

		//printRealVectorFloat(state);

		x_gen = generate_data(5600, -500, 500);
		printFirstLast(x_gen, 3, 100, "x");
		std::vector<float> x2(x_gen.begin(), x_gen.end());

		convolveBlockUpWithDownFIR(y, x2, h, state, audio_decim, audio_upsamp, hUsed, stateUsed);

		cout << " h size = " << h.size() << ", state size = " << state.size() << ", stateUsed size = " << stateUsed.size() << endl;

		//printLastN(const std::vector<float> &vector, const unsigned int N, const char* vector_name)



		/*
		//UP sameple only
		int up_rate = 3;
		std::vector<float> x = {8.0, 13.0, 9.0, 5.0, 2.0, 17.0, 28.0, 4.0, 14.0, 5.0, 12.0, 5.0, 62.0, 62.0, 72.0 ,234.0 ,234.0, 5.0, 12.0 ,21.0};
		std::vector<float> xu;
		upsample (x, xu, up_rate);*/



}


//std::vector<float> xu;
//upsample(x, xu, audio_upsamp);
//printRealVector(x);
//printRealVector(xu);
//convolveBlockFIR(y, x, h, state, audio_decim);
//convolveBlockTest2FIR(y, xu, h, state, audio_decim, audio_upsamp);
