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

	//std::cerr << "mode = " << mode << std::endl;
	int rf_Fs, if_fs, rf_decim, audio_decim, audio_upsamp, audio_taps;	//SHOULD WE MAKE THEM ALL FLOAT?
	float audio_Fs;
	//Set Fs for each processing stage and mode
	if (mode == 1){ rf_Fs = 1440000; if_fs = 288000; audio_Fs = 48000.0; rf_decim = 5; audio_decim = 6; audio_upsamp = 0; audio_taps = 101;}
	else if (mode == 2){ rf_Fs = 2400000; if_fs = 240000; audio_Fs = 44100.0; rf_decim = 10; audio_decim = 800; audio_upsamp = 147; audio_taps = 101*audio_upsamp;}
	else if (mode == 3){ rf_Fs = 960000; if_fs = 320000; audio_Fs = 44100.0; rf_decim = 3; audio_decim = 3200; audio_upsamp = 441; audio_taps = 101*audio_upsamp;}
	else { rf_Fs = 2400000; if_fs = 240000; audio_Fs = 48000.0; rf_decim = 10; audio_decim = 5; audio_upsamp = 0; audio_taps = 101;}

	int rf_Fc = 100000;
	int rf_taps = 151;

	int audio_Fc = 16000;

	int stereo_taps=151;

	// coefficients for the front-end low-pass filter
	std::vector<float> rf_coeff;
	impulseResponseLPF(rf_Fs, rf_Fc, rf_taps, rf_coeff);

	// coefficients for the filter to extract mono audio, Fc=16k
	std::vector<float> audio_coeff;
	if ( (mode == 0) || (mode == 1) ) { impulseResponseLPF(if_fs, audio_Fc, audio_taps, audio_coeff); }
	else if ( (mode == 2) || (mode == 3) ) { impulseResponseLPF(if_fs*audio_upsamp, audio_Fc, audio_taps, audio_coeff); }

	//stereo coefficients
	std::vector<float> carrier_coeff;
	std::vector<float> stereo_coeff;
	bandPass(if_fs, 18.5e3, 19.5e3, stereo_taps, carrier_coeff);
	bandPass(if_fs, 22e3, 54e3, stereo_taps, stereo_coeff);

	// select a block_size that is a multiple of KB
	// and a multiple of decimation factors
	unsigned int block_size;
	if ( (mode == 0) || (mode == 1) ) { block_size = (1024 * rf_decim * audio_decim * 2); }
	else if (mode == 2) { block_size = 7 * audio_decim * rf_decim * 2; }
	else if (mode == 3) { block_size = 3 * audio_decim * rf_decim * 2; }
	std::cerr << "block_size = " << block_size << std::endl;


	// states for rf front-end processing
	float prev_i=0.0, prev_q=0.0;
	std::vector<float> I_state;
	I_state.resize(rf_taps-1, 0.0);
	std::vector<float> Q_state;
	Q_state.resize(rf_taps-1, 0.0);

	// states for Mono processing
	std::vector<float> state_mono;
	state_mono.resize(audio_taps-1, static_cast<float>(0));
	//std::cerr << " state_mono size = " << state_mono.size() << std::endl;

	//states for stereo processing
	std::vector<float> state_stereo;
	state_stereo.resize(stereo_taps-1, static_cast<float>(0));
	std::vector<float> state_carrier;
	state_carrier.resize(stereo_taps-1, static_cast<float>(0));
	std::vector<float> state_stereofilt;
	state_stereofilt.resize(audio_taps-1, static_cast<float>(0));
	std::vector<float> state_allpass;
	state_allpass.resize(int((stereo_taps-1)/2), static_cast<float>(0));
	std::vector<float> state_PLL{0.0,0.0,1.0,0.0,1.0,0};


	// Parameters storing each I and Q block
	std::vector<float> I_in_block;
	std::vector<float> Q_in_block;
	bool flag = false;

	// audio buffer that stores all the audio blocks
	std::vector<float> audio_data; // used to concatenate filtered blocks (audio data)

	//Parameters for debugging
	bool printData = true;
	unsigned int test_block = 2;
	auto start_time = std::chrono::high_resolution_clock::now();
	// if the number of samples in the last block is less than the block size
	// it is fine to ignore the last few samples from the raw IQ file
	for (unsigned int block_id=0; ; block_id++){
			std::vector<float> iq_data(block_size);
			readStdinBlockData(block_size, block_id, iq_data);
			if ((std::cin.rdstate()) != 0){
				std::cerr << "End of input stream reached" << std::endl;
				//std::cerr << "audio_data size = " << audio_data.size() << std::endl;
				//std::cerr << "block_size = " << block_size << std::endl;
				auto stop_time = std::chrono::high_resolution_clock::now();
				std::chrono::duration<double, std::milli> DFT_run_time = stop_time-start_time;
				std::cout << "Program ran for " << DFT_run_time.count() << " milliseconds" << "\n";
				exit(1);
			}
		 if( block_id < 300){ std::cout << "\n___________________Read block " << block_id << "_________________" << std::endl; }
		 //printFirstLastN(iq_data, 5, 5, "iq_data");

		//debugging stuff, temporary
		if ( block_id < test_block  ) { printData = true; }
		else{ printData = false; }

		I_in_block.clear();Q_in_block.clear();
		flag = false;
		//Seperate the IQ data into 2 vectors
		std::partition_copy(iq_data.begin(),
												iq_data.end(),
												std::back_inserter(I_in_block),
												std::back_inserter(Q_in_block),
												[&flag](int) { return flag = !flag; });
		//if( printData ) { std::cerr << "I_in_block size = " << I_in_block.size() << std::endl; }
		//printFirstLastN(I_in_block, 5, 5, "I_in_block");

		// Front-end I data filtering and downsampling
		std::vector<float> I_filt;
		std::vector<float> I_decim;
		convolveBlockFastFIR(I_filt, I_in_block, rf_coeff, I_state, rf_decim, false);
		//if( printData ) { std::cerr << "I_filt size = " << I_filt.size() << std::endl; }
		//printFirstLastN(I_filt, 5, 5, "I_filt");

		// Front-end Q data filtering and downsampling
		std::vector<float> Q_filt;
		std::vector<float> Q_decim;
		convolveBlockFastFIR(Q_filt, Q_in_block, rf_coeff, Q_state, rf_decim, false);

		// FM demod
		std::vector<float> fm_demod;
		fmDemod(fm_demod, I_filt, Q_filt, prev_i, prev_q);
		//if( printData ) { std::cerr << "fmDemod size = " << fm_demod.size() << std::endl; }
		printFirstLastN(fm_demod, 5, 5, "fm_demod");

		//Extracting Mono Audio
		// extract the mono audio data through filtering

		//apply all pass filter
		std::vector<float> audio_allpass;
		allPass(fm_demod, state_allpass, audio_allpass);

		/*
		std::cerr << "mixer" << audio_allpass.size() << std::endl;
		std::cerr << "left audio "<< audio_allpass[0] << std::endl;
		std::cerr << "left audio"<< audio_allpass[1] << std::endl;
		std::cerr << "left audio"<< audio_allpass[2] << std::endl;
		std::cerr << "left audio "<< audio_allpass[1021] << std::endl;
		std::cerr << "left audio "<< audio_allpass[511] << std::endl;
		std::cerr << "left audio "<< audio_allpass[5119] << std::endl;*/

		//filter stereo_taps
		std::vector<float> stereo_filt;
		std::vector<float> carrier_filt;
		convolveBlockFIR(stereo_filt, fm_demod,stereo_coeff, state_stereo);
		convolveBlockFIR(carrier_filt, fm_demod,carrier_coeff, state_carrier);

		//Mono Filtering
		std::vector<float> audio_filt;
		if((mode == 0) || (mode == 1)) { convolveBlockFastFIR(audio_filt, audio_allpass, audio_coeff, state_mono, audio_decim, printData); }
		else if ((mode == 2) || (mode == 3)) { convolveBlockResampleFIR(audio_filt, audio_allpass, audio_coeff, state_mono, audio_decim, audio_upsamp, printData); }
		/*
		if((mode == 0) || (mode == 1)) { convolveBlockFastFIR(audio_filt, fm_demod, audio_coeff, state_mono, audio_decim, printData); }
		else if ((mode == 2) || (mode == 3)) { convolveBlockResampleFIR(audio_filt, fm_demod, audio_coeff, state_mono, audio_decim, audio_upsamp, printData); }
		*/
		//printFirstLastN(audio_filt, 5, 5, "audio_filt");

		//PLL
		std::vector<float> PLL;
		fmPLL(carrier_filt, PLL, state_PLL, 19e3, if_fs, 2.0, 0.0, 0.01);

		//mixer
		std::vector<float> mixer;
		mixer.resize(stereo_filt.size(), 0.0);
		for (unsigned int z=0; z<mixer.size(); z++){
			mixer[z]=stereo_filt[z]*PLL[z]*2;
		}

		//filter after mixing
		std::vector<float> stereo_final;
		if((mode == 0) || (mode == 1)) { convolveBlockFastFIR(stereo_final, mixer, audio_coeff, state_stereofilt, audio_decim,printData); }
		else if ((mode == 2) || (mode == 3)) { convolveBlockResampleFIR(stereo_final, mixer, audio_coeff, state_stereofilt, audio_decim, audio_upsamp,printData); }

		//combination
		std::vector<float> audiodata_L;
		audiodata_L.resize(stereo_final.size(), 0.0);
		std::vector<float> audiodata_R;
		audiodata_R.resize(stereo_final.size(), 0.0);
		for (unsigned int s=0; s<audiodata_L.size(); s++){
			audiodata_L[s]=stereo_final[s]+audio_filt[s];
			audiodata_R[s]=audio_filt[s]-stereo_final[s];
		}
		printFirstLastN(audiodata_L, 5, 5, "audio_data_L");
		printFirstLastN(audiodata_R, 5, 5, "audio_data_R");

		/*
		//Convert audio data to 16-bits and write to standard output
		std::vector<short int> wav_data(audiodata_L.size()*2);
		for ( unsigned int k=0; k<audiodata_L.size(); k++){
			if (std::isnan(audiodata_L[k])) wav_data[k*2] = 0;
			else wav_data[k*2] = static_cast<short int> (audiodata_L[k] * 16384);

			if (std::isnan(audiodata_R[k])) wav_data[k*2+1] = 0;
			else wav_data[k*2+1] = static_cast<short int> (audiodata_R[k] * 16384);
		}
		fwrite(&wav_data[0], sizeof(short int), wav_data.size(), stdout);*/
	}

	// PROGRAM DOESN'T REACH HERE
	//std::cerr << "Run: gnuplot -e 'set terminal png size 1024,768' ../data/Graphing/mono_psd.gnuplot > ../data/Figures/mono_psd.png\n";

	return 0;
}


//Extracting Stereo Audio
// Stereo Carrier Recovery
//  Bandpass-filter 18.5kHz - 19.5kHz
//	PLL	-	19kHz
//	NCO - 38kHz

// Stereo Channel Extraction
//	Bandpass-filer 22kHz - 54kHz

// Stereo Processing
//  Mixer and gain
//  Digital Filtering
//	 Mode 0/1 fast conv
//	 Mode 2/3 resampling conv

//  Stereo Combiner
