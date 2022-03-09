/*
Comp Eng 3DY4 (Computer Systems Integration Project)

Copyright by Nicola Nicolici
Department of Electrical and Computer Engineering
McMaster University
Ontario, Canada
*/

#include "dy4.h"
#include "filter.h"
#include "fourier.h"
#include "genfunc.h"
#include "iofunc.h"
#include "logfunc.h"

int main(int argc, char* argv[])
{

	int mode = 0;
	//Set operating mode based on cmd line arguments
	if(argc < 2){
		std::cerr << "Operating in default mode 0:" << std::endl;
	}else if (argc == 2){
		mode = atoi(argv[1]);
		if(mode > 3){
			std::cerr << "Wrong mode " << mode << std::endl;
			exit(1);}
	}else {
		std::cerr << "Usage: " << argv[0] << std::endl;
		std::cerr << "or " << std::endl;
		std::cerr << "Usage: " << argv[0] << " <mode>" << std::endl;
		std::cerr << "\t\t <mode> is a value from 0 to 3" << std::endl;
		exit(1);
	}

	// Extracting IQ data from raw data
	std::ifstream myData("../data/lab3_iq_samples/samples0.raw", std::ios::binary);
	uint8_t value;
	std::vector<float> iq_data;
	char buf[sizeof(uint8_t)];
	while (myData.read(buf, sizeof(buf)))		//Read 1byte of data and store in buf
	{
			memcpy(&value, buf, sizeof(uint8_t));					//Copy the byte from buf to value
			iq_data.push_back(((float)value - 128)/128);	//Convert to 32-bit float
	}
	std::cout << "iq_data size = " << iq_data.size() << std::endl;

	int rf_Fs, if_fs;	//SHOULD WE MAKE THEM ALL FLOAT?
	float audio_Fs;
	//Set Fs for each processing stage and mode
	if (mode == 1){ rf_Fs = 1440000; if_fs = 288000; audio_Fs = 48000.0; }
	else if (mode == 2){ rf_Fs = 2400000; if_fs = 240000; audio_Fs = 44100.0; }
	else if (mode == 3){ rf_Fs = 960000; if_fs = 320000; audio_Fs = 44100.0; }
	else { rf_Fs = 2400000; if_fs = 240000; audio_Fs = 48000.0; }

	int rf_Fc = 100000;
	int rf_taps = 151;
	int rf_decim = 10;

	int audio_Fc = 16000;
	int audio_taps = 101;
	int audio_decim = 5;

	// coefficients for the front-end low-pass filter
	std::vector<float> rf_coeff;
	impulseResponseLPF(rf_Fs, rf_Fc, rf_taps, rf_coeff);

	// coefficients for the filter to extract mono audio, Fc=16k
	std::vector<float> audio_coeff;
	impulseResponseLPF(if_fs, audio_Fc, audio_taps, audio_coeff);

	// select a block_size that is a multiple of KB
	// and a multiple of decimation factors
	unsigned int block_size = 1024 * rf_decim * audio_decim * 2;
	unsigned int block_count = 0;
	std::cout << "block_size = " << block_size << std::endl;

	// states for rf front-end processing
	float prev_i=0.0, prev_q=0.0;
	std::vector<float> I_state;
	I_state.resize(rf_taps-1, 0.0);
	std::vector<float> Q_state;
	Q_state.resize(rf_taps-1, 0.0);

	std::vector<float> I;
	std::vector<float> Q;
	bool flag = false;
	//Seperate the IQ data into 2 vectors
	std::partition_copy(iq_data.begin(),
											iq_data.end(),
											std::back_inserter(I),
											std::back_inserter(Q),
											[&flag](int) { return flag = !flag; });

	//
	std::cout << "Q size = " << Q.size() << std::endl;
	std::cout << "1" << std::endl;

	std::vector<float> I_in_block;
  std::vector<float> Q_in_block;
	I_in_block.resize(block_size);
	Q_in_block.resize(block_size);

	// states for Mono processing
	std::vector<float> state_mono;
	state_mono.resize(audio_taps-1, 0.0);


	// if the number of samples in the last block is less than the block size
	// it is fine to ignore the last few samples from the raw IQ file
	while ((block_count+1)*block_size < iq_data.size())
	{

		std::cout << "block_count = " << block_count << std::endl;
		std::cout << "I size = " << I.size() << std::endl;

		//RF front end-processing
		// Copy I and Q data blocks of size block_size
		//std::cout << " from = " << block_count*block_size << std::endl;
		//std::cout << " to " << (block_count+1)*block_size << std::endl;

		//I_in_block.clear(); Q_in_block.clear();
		//std::cout << " I_in_block size = " << I_in_block.size() << std::endl;
		//std::cout << " Q_in_block size = " << Q_in_block.size() << std::endl;

		std::copy(I.begin() + block_count*block_size, I.begin() + (block_count+1)*block_size, I_in_block.begin());
		//std::cout << "BW" << std::endl;

		std::copy(Q.begin() + block_count*block_size, Q.begin() + (block_count+1)*block_size, Q_in_block.begin());
		//std::cout << "2" << std::endl;

		/*
		if (block_count == 0 ){
			printRealVector(I_in_block);
			printRealVector(Q_in_block);
		}*/

		// filter to extract the FM channel (I samples are even, Q samples are odd)
		std::vector<float> I_filt;
		convolveBlockFIR(I_filt, I_in_block, rf_coeff, I_state, rf_decim);
		//std::cout << "3" << std::endl;
		std::vector<float> Q_filt;
		convolveBlockFIR(Q_filt, Q_in_block, rf_coeff, Q_state, rf_decim);
		// downsample the I/Q data from the FM channel
		//std::vector<float> I_decim;
		//std::vector<float> Q_decim;
		//downsample(I_decim,I_filt,rf_decim);
		//downsample(Q_decim,Q_filt,rf_decim);
		//std::cout << "4" << std::endl;
		// FM demod
		std::vector<float> fm_demod;
		fmDemod(fm_demod, I_filt, Q_filt, prev_i, prev_q);
		//std::cout << "9" << std::endl;
		//std::cout << "5" << std::endl;
		//Extracting Mono
		// extract the mono audio data through filtering
		std::vector<float> audio_filt;
		convolveBlockFIR(audio_filt, fm_demod, audio_coeff, state_mono, audio_decim);
		//std::cout << "6" << std::endl;

		if((block_count >= 10) && (block_count < 11)){
			//Plot PSD of block after FM demodulation
			// estimate the PSD of the block
			std::vector<float> freq, psd_est;
			estimatePSD(freq, psd_est, fm_demod, 240);		//rf_fs *
			// generate an index vector to be used by logVector on the X axis
			std::vector<float> vector_index;
			genIndexVector(vector_index, fm_demod.size());
			// log the PSD data
			logVector("mono_demod", vector_index, fm_demod);

			//Plot PSD of block after extracting mono
			// estimate the PSD of the block
			freq.clear(); psd_est.clear();
			estimatePSD(freq, psd_est, audio_filt, 240);		//240??XX
			// generate an index vector to be used by logVector on the X axis
			vector_index.clear();
			genIndexVector(vector_index, audio_filt.size());
			// log the PSD data
			logVector("mono_filt", vector_index, audio_filt);

			/*
			//Plot PSD of block after downsampling mono audio
			// estimate the PSD of the block
			freq.clear(); psd_est.clear();
			estimatePSD(freq, psd_est, audio_data, 240);		//240??XX
			// generate an index vector to be used by logVector on the X axis
			vector_index.clear();
			genIndexVector(vector_index, audio_data.size());
			// log the PSD data
			logVector("mono_ds", vector_index, audio_data);*/


		}
		 block_count++;
	}

	std::cout << "Run: gnuplot -e 'set terminal png size 1024,768' ../data/mono_psd.gnuplot > ../data/mono_psd.png\n";







	/*
	//~~~~~~~~~~~~~~~~~~~~~~~ Lab 3 Code ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// binary files can be generated through the
	// Python models from the "../model/" sub-folder
	const std::string in_fname = "../data/fm_demod_10.bin";
	std::vector<float> bin_data;
	readBinData(in_fname, bin_data);

	// generate an index vector to be used by logVector on the X axis
	std::vector<float> vector_index;
	genIndexVector(vector_index, bin_data.size());
	// log time data in the "../data/" subfolder in a file with the following name
	// note: .dat suffix will be added to the log file in the logVector function
	logVector("demod_time", vector_index, bin_data);

	// take a slice of data with a limited number of samples for the Fourier transform
	// note: NFFT constant is actually just the number of points for the
	// Fourier transform - there is no FFT implementation ... yet
	// unless you wish to wait for a very long time, keep NFFT at 1024 or below
	std::vector<float> slice_data = \
		std::vector<float>(bin_data.begin(), bin_data.begin() + NFFT);
	// note: make sure that binary data vector is big enough to take the slice

	// declare a vector of complex values for DFT
	std::vector<std::complex<float>> Xf;
	// ... in-lab ...
	// compute the Fourier transform
	// the function is already provided in fourier.cpp
	DFT(slice_data, Xf);
	// compute the magnitude of each frequency bin
	// note: we are concerned only with the magnitude of the frequency bin
	// (there is NO logging of the phase response)
	std::vector<float> Xmag;
	// ... in-lab ...
	// compute the magnitude of each frequency bin
	// the function is already provided in fourier.cpp
	computeVectorMagnitude(Xf, Xmag);
	// log the frequency magnitude vector
	vector_index.clear();
	genIndexVector(vector_index, Xmag.size());
	logVector("demod_freq", vector_index, Xmag); // log only positive freq

	// for your take-home exercise - repeat the above after implementing
	// your OWN function for PSD based on the Python code that has been provided
	// note the estimate PSD function should use the entire block of "bin_data"
	//
	// ... complete as part of the take-home ...
	std::vector<float> freq, psd_est;
	float Fs = 240;
	estimatePSD(freq, psd_est, bin_data, Fs);
	logVector("demod_psd", freq, psd_est); // log only positive freq

	// if you wish to write some binary files, see below example
	//
	// const std::string out_fname = "../data/outdata.bin";
	// writeBinData(out_fname, bin_data);
	//
	// output files can be imported, for example, in Python
	// for additional analysis or alternative forms of visualization

	// naturally, you can comment the line below once you are comfortable to run GNU plot
	std::cout << "Run: gnuplot -e 'set terminal png size 1024,768' ../data/example.gnuplot > ../data/example.png\n";
	*/
	return 0;
}
