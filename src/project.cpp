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
		else { std::cerr << "Operating in mode:" << mode << std::endl; }
	}else {
		std::cerr << "Usage: " << argv[0] << std::endl;
		std::cerr << "or " << std::endl;
		std::cerr << "Usage: " << argv[0] << " <mode>" << std::endl;
		std::cerr << "\t\t <mode> is a value from 0 to 3" << std::endl;
		exit(1);
	}

	int rf_Fs, if_fs, rf_decim, audio_decim, audio_upsamp=0, audio_taps;	//SHOULD WE MAKE THEM ALL FLOAT?
	float audio_Fs;
	//Set Fs for each processing stage and mode
	if (mode == 1){ rf_Fs = 1440000; if_fs = 288000; audio_Fs = 48000.0; rf_decim = 5; audio_decim = 6; audio_taps = 101;}
	else if (mode == 2){ rf_Fs = 2400000; if_fs = 240000; audio_Fs = 44100.0; rf_decim = 10; audio_decim = 800; audio_upsamp = 147; audio_taps = 101*audio_upsamp;}
	else if (mode == 3){ rf_Fs = 960000; if_fs = 320000; audio_Fs = 44100.0; rf_decim = 3; audio_decim = 3200; audio_upsamp = 441; audio_taps = 101*audio_upsamp;}
	else { rf_Fs = 2400000; if_fs = 240000; audio_Fs = 48000.0; rf_decim = 10; audio_decim = 5; audio_taps = 101;}

	int rf_Fc = 100000;
	int rf_taps = 151;

	int audio_Fc = 16000;

	// coefficients for the front-end low-pass filter
	std::vector<float> rf_coeff;
	impulseResponseLPF(rf_Fs, rf_Fc, rf_taps, rf_coeff);

	// coefficients for the filter to extract mono audio, Fc=16k
	std::vector<float> audio_coeff;
	impulseResponseLPF(if_fs, audio_Fc, audio_taps, audio_coeff);

	// select a block_size that is a multiple of KB
	// and a multiple of decimation factors
	unsigned int block_size;
	if ( (mode == 0) || (mode == 1) ) { block_size = (1024 * rf_decim * audio_decim * 2); }
	else if ( (mode == 2) || (mode == 3) ) {
		//block_size = (1024 * rf_decim * audio_decim * 2)/audio_upsamp;
		block_size = 112000;
		//block_size = 16000;
	}
	std::cerr << "block_size = " << block_size << std::endl;


	// states for rf front-end processing
	float prev_i=0.0, prev_q=0.0;
	std::vector<float> I_state;
	I_state.resize(rf_taps-1, 0.0);
	std::vector<float> Q_state;
	Q_state.resize(rf_taps-1, 0.0);

	// states for Mono processing
	std::vector<float> state_mono;
	state_mono.resize(audio_taps-1, 0.0);
	std::cerr << " state_mono size = " << state_mono.size() << std::endl;

	// Parameters storing each I and Q block
	std::vector<float> I_in_block;
	std::vector<float> Q_in_block;
	bool flag = false;

	// audio buffer that stores all the audio blocks
	std::vector<float> audio_data; // used to concatenate filtered blocks (audio data)

	//Parameters for debugging
	bool printData = true;
	unsigned int test_block = 0;
	//std::cerr << "mode = " << mode << std::endl;

	// if the number of samples in the last block is less than the block size
	// it is fine to ignore the last few samples from the raw IQ file
	for (unsigned int block_id=0; ; block_id++){
			std::vector<float> iq_data(block_size);
			readStdinBlockData(block_size, block_id, iq_data);
			if ((std::cin.rdstate()) != 0){
				std::cerr << "End of input stream reached" << std::endl;
				std::cerr << "audio_data size = " << audio_data.size() << std::endl;
				//printFirstLast(audio_data, "audio_data");
				std::cerr << "block_size = " << block_size << std::endl;
				exit(1);
			}
		 if( block_id < 3){ std::cerr << "Read block " << block_id << std::endl; }

		//debugging stuff, temporary
		if ( block_id == test_block  ) { printData = true; }
		else{ printData = false; }

		I_in_block.clear();Q_in_block.clear();
		flag = false;
		//Seperate the IQ data into 2 vectors
		std::partition_copy(iq_data.begin(),
												iq_data.end(),
												std::back_inserter(I_in_block),
												std::back_inserter(Q_in_block),
												[&flag](int) { return flag = !flag; });
		if( printData ) { std::cerr << "I_in_block size = " << I_in_block.size() << std::endl; }

		// Front-end I data filtering and downsampling
		std::vector<float> I_filt;
		std::vector<float> I_decim;
		convolveBlockFFIR(I_filt, I_in_block, rf_coeff, I_state, rf_decim, false);
		if( printData ) { std::cerr << "I_filt size = " << I_filt.size() << std::endl; }

		// Front-end Q data filtering and downsampling
		std::vector<float> Q_filt;
		std::vector<float> Q_decim;
		convolveBlockFFIR(Q_filt, Q_in_block, rf_coeff, Q_state, rf_decim, false);

		// FM demod
		std::vector<float> fm_demod;
		fmDemod(fm_demod, I_filt, Q_filt, prev_i, prev_q);
		if( printData ) { std::cerr << "fmDemod size = " << fm_demod.size() << std::endl; }

		//Extracting Mono Audio
		// extract the mono audio data through filtering
		std::vector<float> audio_filt;

		if((mode == 0) || (mode == 1)) {
			//std::cerr << " DOING NORMAL FIR" << std::endl;
			convolveBlockFFIR(audio_filt, fm_demod, audio_coeff, state_mono, audio_decim, printData);
		}
		else if ((mode == 2) || (mode == 3)) {
			//std::cerr << " DOING UP SAMPLING FIR" << std::endl;
			convolveBlockUpFIR(audio_filt, fm_demod, audio_coeff, state_mono, audio_decim, audio_upsamp, printData);
			if( block_id < 2){
				//printFirstLast(fm_demod, "fm_demod");
				printFirstLast(state_mono, "state_mono");

			}
			exit(0);
		}
		if( printData ) { std::cerr << "audio_filt size = " << audio_filt.size() << std::endl; }


		//Concatenate the audio data
		//audio_data.insert( audio_data.end(), audio_filt.begin(), audio_filt.end());

		if(block_id == 1){
			//Plot PSD of block after FM demodulation
			// estimate the PSD of the block
			std::vector<float> freq, psd_est;
			estimatePSD(freq, psd_est, fm_demod, 240);
			//printRealVector(psd_est);
			// generate an index vector to be used by logVector on the X axis
			std::vector<float> vector_index;
			genIndexVector(vector_index, fm_demod.size());
			// log the PSD data
			logVector("mono_demod", vector_index, psd_est);

			//Plot PSD of block after extracting mono
			// estimate the PSD of the block
			freq.clear(); psd_est.clear();
			estimatePSD(freq, psd_est, audio_filt, 240);
			//printRealVector(psd_est);
			// generate an index vector to be used by logVector on the X axis
			vector_index.clear();
			genIndexVector(vector_index, audio_filt.size());
			// log the PSD data
			logVector("mono_filt", vector_index, psd_est);
		}

		/*
		//Convert audio data to 16-bits and write to standard output
		std::vector<short int> wav_data(audio_filt.size());
		for ( unsigned int k=0; k<audio_filt.size(); k++){
			if (std::isnan(audio_filt[k])) wav_data[k] = 0;
			else wav_data[k] = static_cast<short int> (audio_filt[k] * 16384);
		}
		fwrite(&wav_data[0], sizeof(short int), wav_data.size(), stdout);*/

	}

	// PROGRAM DOESN'T REACH HERE
	//std::cerr << "Run: gnuplot -e 'set terminal png size 1024,768' ../data/Graphing/mono_psd.gnuplot > ../data/Figures/mono_psd.png\n";

	return 0;
}

/* // seperated upsample, conv, and downsample
std::vector<float> upsamp_out, conv_out;
upsample(fm_demod, upsamp_out, audio_upsamp);
std::cerr << " FINSIHED UPSAMPLE" << std::endl;
convolveBlockTFIR(audio_filt, upsamp_out, audio_coeff, state_mono, audio_decim, audio_upsamp, false);
//downsample(audio_filt, conv_out, audio_decim);
std::cerr << " FINSIHED DOWNSAMPLE" << std::endl;*/

/*
// seperated upsample and conv-down
std::vector<float> upsamp_out;
//upsample(fm_demod, upsamp_out, audio_upsamp);
//std::cerr << " upsamp out size = " << upsamp_out.size() << std::endl;*/
