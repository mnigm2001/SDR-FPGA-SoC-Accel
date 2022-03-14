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
	//std::cout << "iq_data size = " << iq_data.size() << std::endl;
	myData.close();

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
	//std::cout << "block_size = " << block_size << std::endl;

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

	//std::vector<float> I_in_block;
  //std::vector<float> Q_in_block;
	//I_in_block.resize(block_size/2);
	//Q_in_block.resize(block_size/2);


	// states for Mono processing
	std::vector<float> state_mono;
	state_mono.resize(audio_taps-1, 0.0);

	// audio buffer that stores all the audio blocks
	std::vector<float> audio_data; // used to concatenate filtered blocks (audio data)

	//audio_data.resize(((iq_data.size()/block_size)*block_size)/(2*rf_decim*audio_decim));
	//std::cout << "audio_data size = " << audio_data.size() << std::endl;

	//Parameters for debugging
	int seperate = 0;
	//if ( seperate == 1 )
		//std::cout << "\nC++ Code with seperated filtering and downsampling" << std::endl;
	//else if ( seperate == 0 )
		//std::cout << "\nC++ Code with COMBINED filtering and downsampling" << std::endl;

	bool printData = false;
	int test_block = 10;

	// if the number of samples in the last block is less than the block size
	// it is fine to ignore the last few samples from the raw IQ file
	while ((block_count+1)*block_size < iq_data.size())			//~~~~~~~~~~~~~~~~~`~~ !!!!!!!!!11`
	{

		/*
		for (unsigned int block_id=0; ; block_id++){
			std::vector<float> block_data(block_size);
			readStdinBlockData(block_size, block_id, block_data);
			if ((std::cin.rdstate()) != 0){
				std::cerr << "End of input stream reached" << std::endl;
				exit(1);
			}
			std::cerr << "Read block " << block_id << std::endl;
		}*/

		if ( block_count == test_block  ) {
			//std::cout << "block_count = " << block_count << std::endl;
			printData = true;
		}
		else{
			printData = false;
		}


		//RF front end-processing
		// Copy I and Q data blocks of size block_size
		std::vector<float> I_in_block;
		std::vector<float> Q_in_block;
		I_in_block.resize(block_size/2);
		Q_in_block.resize(block_size/2);

		std::copy(I.begin() + block_count*block_size/2, I.begin() + (block_count+1)*block_size/2, I_in_block.begin());
		std::copy(Q.begin() + block_count*block_size/2, Q.begin() + (block_count+1)*block_size/2, Q_in_block.begin());

		std::vector<float> I_filt;
		std::vector<float> I_decim;
		if ( seperate == 1 ) {
			// filter to extract the FM channel (I samples are even, Q samples are odd)
			convolveBlockFIR(I_filt, I_in_block, rf_coeff, I_state, printData);
			//Front-end downsampling
			downsample(I_decim,I_filt,rf_decim);
			if (block_count == test_block) {
				printFirstLast(I_filt, "Filtered FR-end");
				printFirstLast(I_decim, "Down sampled FR-end");
			}
		}
		else if ( seperate == 0 ) {
			convolveBlockFFIR(I_filt, I_in_block, rf_coeff, I_state, rf_decim);
			//if (block_count == test_block )
				//printFirstLast(I_filt, "Filtered FR-end");
		}

		// Front end Q filtering and downsampling
		std::vector<float> Q_filt;
		std::vector<float> Q_decim;
		if ( seperate == 1 ) {
			convolveBlockFIR(Q_filt, Q_in_block, rf_coeff, Q_state, printData);
			downsample(Q_decim,Q_filt,rf_decim);
		}
		else if ( seperate == 0 ) {
			convolveBlockFFIR(Q_filt, Q_in_block, rf_coeff, Q_state, rf_decim);
		}

		// FM demod
		std::vector<float> fm_demod;
		if ( seperate == 1 ) {
			fmDemod(fm_demod, I_decim, Q_decim, prev_i, prev_q);
		}
		else if ( seperate == 0 ) {
			fmDemod(fm_demod, I_filt, Q_filt, prev_i, prev_q);
		}

		//if (block_count == test_block)
			//printFirstLast(fm_demod, "fmDemod");

		//~~~~~~~~~~~~~~~~~~``` Extracting Mono
		// extract the mono audio data through filtering
		std::vector<float> audio_filt;
		std::vector<float> audio_block;
		if ( seperate == 1 ) {
			convolveBlockFIR(audio_filt, fm_demod, audio_coeff, state_mono, printData);
			downsample(audio_block,audio_filt,audio_decim);
			if (block_count == test_block) {
				//printFirstLast(audio_filt, "filtered mono audio");
				//printFirstLast(audio_block, "downsampled mono audio");
			}
		}
		else if ( seperate == 0 ) {
			convolveBlockFFIR(audio_filt, fm_demod, audio_coeff, state_mono, audio_decim);
			//if (block_count == test_block)
				//printFirstLast(audio_filt, "filtered mono audio");
		}


		//Concatenate the audio data
		if ( seperate == 1 ) {
			audio_data.insert( audio_data.end(), audio_block.begin(), audio_block.end());
		}
		else if ( seperate == 0 ) {
			audio_data.insert( audio_data.end(), audio_filt.begin(), audio_filt.end());
		}

		if(block_count == 5){
			//Plot PSD of block after FM demodulation
			// estimate the PSD of the block
			std::vector<float> freq, psd_est;
			estimatePSD(freq, psd_est, fm_demod, 240);		//rf_fs *
			//printRealVector(psd_est);
			// generate an index vector to be used by logVector on the X axis
			std::vector<float> vector_index;
			genIndexVector(vector_index, fm_demod.size());
			// log the PSD data
			logVector("mono_demod", vector_index, psd_est);

			//Plot PSD of block after extracting mono
			//
			freq.clear(); psd_est.clear();
			estimatePSD(freq, psd_est, audio_filt, 240);		//240??XX
			//printRealVector(psd_est);
			// generate an index vector to be used by logVector on the X axis
			vector_index.clear();
			genIndexVector(vector_index, audio_filt.size());
			// log the PSD data
			logVector("mono_filt", vector_index, psd_est);

			/*
			// estimate the PSD of the block
			freq.clear(); psd_est.clear();
			estimatePSD(freq, psd_est, audio_block, 240);		//240??XX
			// generate an index vector to be used by logVector on the X axis
			vector_index.clear();
			genIndexVector(vector_index, audio_block.size());
			// log the PSD data
			logVector("mono_ds", vector_index, audio_block);*/

		}
		//Write block
		std::vector<short int> wav_data(block_size);
		for ( unsigned int k=0; k<audio_filt.size(); k++){
			if (std::isnan(audio_filt[k])) wav_data[k] = 0;
			else wav_data[k] = static_cast<short int> (audio_filt[k] * 16384);
		}
		fwrite(&wav_data[0], sizeof(short int), wav_data.size(), stdout);
		//printRealVector(wav_data);

		/*
		if(block_count == test_block){
			std::cout << "Printing float vector of size " << wav_data.size() << "\n";
			for (unsigned int i = 0; i < wav_data.size(); i++)
				std::cout << wav_data[i] << " ";
			std::cout << "\n";
		}*/


		block_count++;
	}
	//std::cout << "audio_data size = " << audio_data.size() << std::endl;
	//printFirstLast(audio_data, "audio_data");

	//const std::string out_fname = "../data/mono_audio.bin";
	//writeBinData(out_fname, audio_data);
	//write_audio_data(out_fname, audio_data,	audio_data);

	//std::cout << "Run: gnuplot -e 'set terminal png size 1024,768' ../data/Graphing/mono_psd.gnuplot > ../data/Figures/mono_psd.png\n";

	return 0;
}
