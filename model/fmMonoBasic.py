#
# SDR receiver and DSP support
#
# Copyright by Nicola Nicolici
# Department of Electrical and Computer Engineering
# McMaster University
# Ontario, Canada
#

"""File-based mono FM model with PSD plots and WAV output.

Run from model/ with unsigned 8-bit interleaved IQ at
../data/iq_samples/samples0.raw, sampled at 2.4 Msamples/s. For example, from
the repository root, capture five seconds at a locally available frequency:

    mkdir -p data/iq_samples
    rtl_sdr -f 99.9M -s 2.4M -n 12000000 data/iq_samples/samples0.raw

The model normalizes byte samples as (value - 128) / 128 and writes PSD plots
and audio under data/. Capture files are external inputs and are not included.
"""

import matplotlib.pyplot as plt
import numpy as np
from scipy.io import wavfile
from scipy import signal
import math

# use fmDemodArctan and fmPlotPSD
from fmSupportLib import fmDemodArctan, fmPlotPSD, impResponse, lpFilter

# the radio-frequency (RF) sampling rate
# this sampling rate is either configured on RF hardware
# or documented when a raw file with IQ samples is provided
rf_Fs = 2.4e6

# the cutoff frequency to extract the FM channel from raw IQ data
rf_Fc = 100e3

# the number of taps for the low-pass filter to extract the FM channel
# this default value for the width of the impulse response should be changed
# depending on some target objectives, like the width of the transition band
# and/or the minimum expected attenuation from the pass to the stop band
rf_taps = 151

# the decimation rate when reducing the front end sampling rate (i.e., RF)
# to a smaller samping rate at the intermediate frequency (IF) where
# the demodulated data will be split into the mono/stereo/radio data channels
rf_decim = 10

# audio sampling rate (we assume audio will be at 48 KSamples/sec)
audio_Fs = 48e3
# should be the same as rf_Fs / rf_decim / audio_decim

# Mono-channel settings
# (cutoff freq, audio taps, decimation rate, ...)
audio_Fc = 	16e3			# change as needed
audio_decim = 5			# change as needed
audio_taps = 151			# change as you see fit

# Select SciPy/reference processing (0) or custom DSP processing (1).
use_custom_dsp = 0

if __name__ == "__main__":

	# read the raw IQ data from the recorded file
	# IQ data is assumed to be in 8-bits unsigned (and interleaved)
	in_fname = "../data/iq_samples/samples0.raw"
	raw_data = np.fromfile(in_fname, dtype='uint8')
	print("Read raw RF data from \"" + in_fname + "\" in unsigned 8-bit format")
	# IQ data is normalized between -1 and +1 in 32-bit float format
	iq_data = (np.float32(raw_data) - 128.0)/128.0
	print("Reformatted raw RF data to 32-bit float format (" + str(iq_data.size * iq_data.itemsize) + " bytes)")

	# coefficients for the front-end low-pass filter
	rf_coeff = signal.firwin(rf_taps, rf_Fc/(rf_Fs/2), window=('hann'))

	# filter to extract the FM channel (I samples are even, Q samples are odd)
	i_filt = signal.lfilter(rf_coeff, 1.0, iq_data[0::2])
	q_filt = signal.lfilter(rf_coeff, 1.0, iq_data[1::2])

	# downsample the FM channel
	i_ds = i_filt[::rf_decim]
	q_ds = q_filt[::rf_decim]

	# set up the subfigures for plotting
	subfig_height = np.array([0.8, 2, 1.6]) # relative heights of the subfigures
	plt.rc('figure', figsize=(7.5, 7.5))	# the size of the entire figure
	fig, (ax0, ax1, ax2) = plt.subplots(nrows=3, gridspec_kw={'height_ratios': subfig_height})
	fig.subplots_adjust(hspace = .6)

	# FM demodulator (check the library)
	fm_demod, dummy = fmDemodArctan(i_ds, q_ds)
	# we use a dummy because there is no state for this single-pass model

	# PSD after FM demodulation
	fmPlotPSD(ax0, fm_demod, (rf_Fs/rf_decim)/1e3, subfig_height[0],\
	 		'Demodulated FM (full recording)')

	# coefficients for the filter to extract mono audio
	if use_custom_dsp == 0:
		# SciPy windowed FIR design for the mono audio cutoff.
		audio_coeff = signal.firwin(audio_taps, audio_Fc/(240e3/2), window=('hann'))

	else:
		# Custom low-pass impulse response.
		audio_coeff = impResponse(audio_taps,240e3,audio_Fc)

	# extract the mono audio data through filtering
	if use_custom_dsp == 0:
		# SciPy FIR filtering.
		audio_filt = signal.lfilter(audio_coeff, 1.0, fm_demod)
	else:
		# Custom full-recording convolution.
		audio_filt = lpFilter(audio_coeff, fm_demod)

	# PSD after extracting mono audio
	fmPlotPSD(ax1, audio_filt, (rf_Fs/rf_decim)/1e3, subfig_height[1], 'Extracted Mono')

	# downsample audio data (see the principle for i_ds or q_ds)
	audio_data = audio_filt[::audio_decim]

	# PSD after decimating mono audio
	fmPlotPSD(ax2, audio_data, audio_Fs/1e3, subfig_height[2], 'Downsampled Mono Audio')

	# save PSD plots
	fig.savefig("../data/fmMonoBasic.png")
	plt.show()

	# write audio data to file (assumes audio_data samples are -1 to +1)
	out_fname = "../data/fmMonoBasic.wav"
	wavfile.write(out_fname, int(audio_Fs), np.int16((audio_data/2)*32767))
	# during FM transmission audio samples in the mono channel will contain
	# the sum of the left and right audio channels; hence, we first
	# divide by two the audio sample value and then we rescale to fit
	# in the range offered by 16-bit signed int representation
	print("Written audio samples to \"" + out_fname + "\" in signed 16-bit format")
