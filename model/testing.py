
import matplotlib.pyplot as plt
import numpy as np
from scipy.io import wavfile
from scipy import signal
import math

# use fmDemodArctan and fmPlotPSD
from fmSupportLib import fmDemodArctan, fmPlotPSD, impResponse, lpFilter

rf_Fs = 2.4e6
rf_Fc = 100e3
rf_taps = 151
rf_decim = 10
audio_Fs = 48e3

audio_Fc = 	16e3			# change as needed (see spec in lab document)
audio_decim = 5			# change as needed (see spec in lab document)
audio_taps = 151			# change as you see fit

il_vs_th = 0

if __name__ == "__main__":

	'''
	# read the raw IQ data from the recorded file
	# IQ data is assumed to be in 8-bits unsigned (and interleaved)
	in_fname = "../data/lab3_iq_samples/samples0.raw"
	raw_data = np.fromfile(in_fname, dtype='uint8')
	print(raw_data)
	print("Read raw RF data from \"" + in_fname + "\" in unsigned 8-bit format")
	# IQ data is normalized between -1 and +1 in 32-bit float format
	iq_data = (np.float32(raw_data) - 128.0)/128.0
	print(iq_data)
	print("Reformatted raw RF data to 32-bit float format (" + str(iq_data.size * iq_data.itemsize) + " bytes)")

	# coefficients for the front-end low-pass filter
	rf_coeff = signal.firwin(rf_taps, rf_Fc/(rf_Fs/2), window=('hann'))

	# filter to extract the FM channel (I samples are even, Q samples are odd)
	i_filt = signal.lfilter(rf_coeff, 1.0, iq_data[0::2])
	q_filt = signal.lfilter(rf_coeff, 1.0, iq_data[1::2])

	# # downsample the FM channel
	# i_ds = i_filt[::rf_decim]
	# q_ds = q_filt[::rf_decim]
	#
	# # set up the subfigures for plotting
	# subfig_height = np.array([0.8, 2, 1.6]) # relative heights of the subfigures
	# plt.rc('figure', figsize=(7.5, 7.5))	# the size of the entire figure
	# fig, (ax0, ax1, ax2) = plt.subplots(nrows=3, gridspec_kw={'height_ratios': subfig_height})
	# fig.subplots_adjust(hspace = .6)
	#
	# # FM demodulator (check the library)
	# fm_demod, dummy = fmDemodArctan(i_ds, q_ds)
	# # we use a dummy because there is no state for this single-pass model
	#
	# # PSD after FM demodulation
	# fmPlotPSD(ax0, fm_demod, (rf_Fs/rf_decim)/1e3, subfig_height[0],\
	#  		'Demodulated FM (full recording)')'''

	vec = [1.0,2.0,3.0,4.0,5.0,6.0,7.0,8.0,9.0,10.0]
	vec2 = vec[::3]
	print(vec2)
