#
# Comp Eng 3DY4 (Computer Systems Integration Project)
#
# Copyright by Nicola Nicolici
# Department of Electrical and Computer Engineering
# McMaster University
# Ontario, Canada
#

import numpy as np
import math, cmath

'''
def CDR(rds_RRC_out, rds_SPS):
	start = 158
	sampling_point_array = np.zeros(len(rds_RRC_out))
	for i in range(start, len(sampling_point_array), rds_SPS):
		#sampling_point_array[int(i/14)-1] = rds_RRC_out[i]
		sampling_point_array[i] = rds_RRC_out[i]
	input = np.zeros(90)
	for i in range(0, len(input)):
		input[i] = sampling_point_array[int((i-start)/rds_SPS)]

	return output, state
'''
'''
TO DO:
- shrink the input
- deal with the irregular start sampling point if any

'''

def framesync(input1):
    
	h=[[1,0,0,0,0,0,0,0,0,0],
[0,1,0,0,0,0,0,0,0,0],
[0,0,1,0,0,0,0,0,0,0],
[0,0,0,1,0,0,0,0,0,0],
[0,0,0,0,1,0,0,0,0,0],
[0,0,0,0,0,1,0,0,0,0],
[0,0,0,0,0,0,1,0,0,0],
[0,0,0,0,0,0,0,1,0,0],
[0,0,0,0,0,0,0,0,1,0],
[0,0,0,0,0,0,0,0,0,1],
[1,0,1,1,0,1,1,1,0,0],
[0,1,0,1,1,0,1,1,1,0],
[0,0,1,0,1,1,0,1,1,1],
[1,0,1,0,0,0,0,1,1,1],
[1,1,1,0,0,1,1,1,1,1],
[1,1,0,0,0,1,0,0,1,1],
[1,1,0,1,0,1,0,1,0,1],
[1,1,0,1,1,1,0,1,1,0],
[0,1,1,0,1,1,1,0,1,1],
[1,0,0,0,0,0,0,0,0,1],
[1,1,1,1,0,1,1,1,0,0],
[0,1,1,1,1,0,1,1,1,0],
[0,0,1,1,1,1,0,1,1,1],
[1,0,1,0,1,0,0,1,1,1],
[1,1,1,0,0,0,1,1,1,1],
[1,1,0,0,0,1,1,0,1,1]]
	n=0
	flag=0
	while flag==0:
		s=np.matmul(input1[n:26+n],h)
		print(s)
		if (s==[1,1,1,1,0,1,1,0,0,0]).any():
			flag==1
			n+=26
			block='A'
		else if (s==[1,1,1,1,0,1,0,1,0,0]).any():
			flag==1
			n+=26
			block='B'
        else if (s==[1,0,0,1,0,1,1,1,0,0]).any():
			flag==1
			n+=26
			block='C'
        else if (s==[1,0,0,1,0,1,1,0,0,0]).any():
			flag==1
			n+=26
			block='D'
        else:
            n+=1
    

    



def CDR(input1, start, rds_SPS):

	#store sampling points from input


	start_init =100
	MAX_start_limit = 400
	break_limit = 5
	break_count = 0
	irreruglar_pairs = np.zeros(2) #0: value from last block, 1:irreruglar_pair
	unpaired = True
	limit = 0.3
	print("START VALUE =",start_init)
	while(start_init < MAX_start_limit):
		start = start_init
		break_count = 0
		while(unpaired and break_count<break_limit):
			sampling_point_array = np.zeros(len(input1))
			size=0
			for i in range(start, len(sampling_point_array), rds_SPS):
				sampling_point_array[i] = input1[i]
				size += 1

			#Removing zeros
			print("______________START VALUE =", start, end='_______________\n')
			print("break count = ", break_count)
			samples = copyFrom(sampling_point_array, rds_SPS, start, size)
			print("passed copy from")

			for i in range(0,len(samples), 2):
				if((i+1)<len(samples)):
					#print("PASSED OUT OF BOUNDS")
					if((samples[i] < 0 and samples[i+1] < 0) or (samples[i] > 0 and samples[i+1] > 0)):
						print("i = ", i, "samples[i] = ", samples[i], "samples[i+1] = ", samples[i+1])
						print("------irregular pair detected------")
						#checks the limit condition
						if(abs(samples[i]) < 0.3 or abs(samples[i+1]) < 0.3):
							if(abs(samples[i]) < 0.3):
								samples[i] = -1*samples[i]
								print("dealt with by inverting input[",i,"]")
							elif(abs(samples[i+1]) < 0.3):
								samples[i+1] = -1*samples[i+1]
								print("dealt with by inverting input[",i+1,"]")
						#changes starting position
						else:
							start = start + rds_SPS
							print("could not invert either samples, restarting from sample ", start, "..")
							break_count += 1
							unpaired = True
							break
					else:
						#print("UNPAIRED == FALSE")
						unpaired = False

		print("break_count = ", break_count)
		if(break_count == break_limit):
			print("EXCEEDED BREAK LIMIT")
			start_init += 2
			print("start_init = ", start_init)
		else:
			break


	print("No irregular pairs found")
	print(samples)
	return samples

def copyFrom(sampling_point_array, rds_SPS, start, size):
	output = np.zeros(size)

	for i in range(start,len(sampling_point_array), rds_SPS):
		output[int((i-start)/rds_SPS)] = sampling_point_array[i]
		#print("for i = ",i,"output[",int((i-start)/rds_SPS),"] = ", sampling_point_array[i])

	return output


def impulseResponseRootRaisedCosine(Fs, N_taps):

	"""
	Root raised cosine (RRC) filter

	Fs  		sampling rate at the output of the resampler in the RDS path
				sampling rate must be an integer multipler of 2375
				this integer multiple is the number of samples per symbol

	N_taps  	number of filter taps

	"""

	# duration for each symbol - should NOT be changed for RDS!
	T_symbol = 1/2375.0

	# roll-off factor (must be greater than 0 and smaller than 1)
	# for RDS a value in the range of 0.9 is a good trade-off between
	# the excess bandwidth and the size/duration of ripples in the time-domain
	beta = 0.90

	# the RRC inpulse response that will be computed in this function
	impulseResponseRRC = np.empty(N_taps)

	for k in range(N_taps):
		t = float((k-N_taps/2))/Fs
		# we ignore the 1/T_symbol scale factor
		if t == 0.0: impulseResponseRRC[k] = 1.0 + beta*((4/math.pi)-1)
		elif t == -T_symbol/(4*beta) or t == T_symbol/(4*beta):
			impulseResponseRRC[k] = (beta/np.sqrt(2))*(((1+2/math.pi)* \
					(math.sin(math.pi/(4*beta)))) + ((1-2/math.pi)*(math.cos(math.pi/(4*beta)))))
		else: impulseResponseRRC[k] = (math.sin(math.pi*t*(1-beta)/T_symbol) +  \
					4*beta*(t/T_symbol)*math.cos(math.pi*t*(1+beta)/T_symbol))/ \
					(math.pi*t*(1-(4*beta*t/T_symbol)*(4*beta*t/T_symbol))/T_symbol)

	# returns the RRC impulse response to be used by convolution
	return impulseResponseRRC

def allPass(input_block, state_block):
    output_block= np.concatenate((state_block,input_block[:-len(state_block)]))
    state_block=input_block[-len(state_block):]

    return output_block,state_block

def fmPll(pllIn, freq, Fs, state, ncoScale = 2.0, phaseAdjust = 0.0, normBandwidth = 0.01,):

	# scale factors for proportional/integrator terms
	# these scale factors were derived assuming the following:
	# damping factor of 0.707 (1 over square root of 2)
	# there is no oscillator gain and no phase detector gain
	Cp = 2.666
	Ci = 3.555

	# gain for the proportional term
	Kp = (normBandwidth)*Cp
	# gain for the integrator term
	Ki = (normBandwidth*normBandwidth)*Ci

	# output array for the NCO
	ncoOut = np.empty(len(pllIn)+1)
	ncoOutQ = np.empty(len(pllIn)+1)

	# initialize internal state
	#integrator = 0.0
	#phaseEst = 0.0
	#feedbackI = 1.0
	#feedbackQ = 0.0
	#ncoOut[0] = 1.0
	#trigOffset = 0
	integrator = state[0]
	phaseEst = state[1]
	feedbackI = state[2]
	feedbackQ = state[3]
	ncoOut[0] = state[4]
	trigOffset = state[5]
	ncoOutQ[0] = state[6]
	# note: state saving will be needed for block processing

	for k in range(len(pllIn)):

		# phase detector
		errorI = pllIn[k] * (+feedbackI)  # complex conjugate of the
		errorQ = pllIn[k] * (-feedbackQ)  # feedback complex exponential

		# four-quadrant arctangent discriminator for phase error detection
		errorD = math.atan2(errorQ, errorI)

		# loop filter
		integrator = integrator + Ki*errorD

		# update phase estimate
		phaseEst = phaseEst + Kp*errorD + integrator

		# internal oscillator
		trigOffset += 1
		trigArg = 2*math.pi*(freq/Fs)*(trigOffset) + phaseEst
		feedbackI = math.cos(trigArg)
		feedbackQ = math.sin(trigArg)
		ncoOut[k+1] = math.cos(trigArg*ncoScale + phaseAdjust)
		ncoOutQ[k+1] = math.sin(trigArg*ncoScale + phaseAdjust)

	stateout = [integrator, phaseEst, feedbackI, feedbackQ, ncoOut[-1], trigOffset, ncoOutQ[-1]]
	# for stereo only the in-phase NCO component should be returned
	# for block processing you should also return the state
	return ncoOut, ncoOutQ, stateout
	# for RDS add also the quadrature NCO component to the output


#Function to generate impulse response coefficients
def bandPass(N_taps,Fs, Fb,Fe):
	coeff = np.zeros(N_taps)
	Normcenter = ((Fe+Fb)/2)/(Fs/2)
	Normpass = (Fe-Fb)/(Fs/2)

	for i in range(0,N_taps):
		if (i==(N_taps-1)/2):
			coeff[i] = Normpass
		else:
			coeff[i] = Normpass*((np.sin(np.pi*Normpass/2*(i-(N_taps-1)/2)))/(np.pi*Normpass/2*(i-(N_taps-1)/2)))

		coeff[i]= coeff[i]*np.cos(i*(np.pi)*Normcenter)
		coeff[i] = coeff[i]*(np.sin(i*np.pi/N_taps))**2
	return coeff



#Function to generate impulse response coefficients
def impResponse(N_taps,Fs, Fc):
	coeff = np.zeros(N_taps)
	NormFc = Fc/(Fs/2)
	for i in range(0,N_taps):
		if (i==(N_taps-1)/2):
			coeff[i] = NormFc
		else:
			coeff[i] = NormFc*((np.sin(np.pi*NormFc*(i-(N_taps-1)/2)))/(np.pi*NormFc*(i-(N_taps-1)/2)))
		coeff[i] = coeff[i]*(np.sin(i*np.pi/N_taps))**2
	return coeff

def convolveBlockResampleFIR(x, h, state, audio_decim, audio_upsamp):
	output_filt = np.zeros(int(len(x)*audio_upsamp/audio_decim))
	#print("x size = ", len(x), " h size = ", len(h), " output_filt size = ", len(output_filt), end='\n')
	for m in range(0, len(x)*audio_upsamp, audio_decim):
		phase = m%audio_upsamp
		for n in range(phase, len(h), audio_upsamp):
			if (m-n >= 0):
				#print("m = ", m, " n = ", n, " m-n ", m-n," m/decim = ", m/audio_decim, " m-n/decim = ", (m-n)/audio_upsamp, end='\n')
				output_filt[int(m/audio_decim)] += h[n] * x[int((m-n)/audio_upsamp)]
			else:
				output_filt[int(m/audio_decim)] += h[n] * state[m-n+len(state)]
		output_filt[int(m/audio_decim)] = output_filt[int(m/audio_decim)] * audio_upsamp

	k = audio_upsamp-1
	for i in range(audio_upsamp*len(x)-len(state), audio_upsamp*len(x)-audio_upsamp, audio_upsamp):
		state[k] = x[int((i/audio_upsamp)) + 1]
		k += audio_upsamp

	return output_filt, state

def convolveBlockFastFIR(x, h, state, audio_decim):
	#print("audio_decim =",audio_decim)
	#print("x.size = ",len(x))
	output_filt = np.zeros((int)(np.size(x)/audio_decim))
	#output_filt = np.zeros(1024)
	for m in range(0, len(x), audio_decim):
		for n in range(0, len(h)):
			if (m-n >= 0):
				output_filt[(int)(m/audio_decim)]	+= h[n] * x[m-n]
			else:
				output_filt[(int)(m/audio_decim)] += h[n] * state[m-n+len(state)]

	#prepare the next state
	k = 0
	for i in range(len(x)-len(state), len(x)):
		state[k] = x[i]
		k+=1

	return output_filt, state
#Function to filter data in a single pass
def lpFilter(h, x):
	y = np.zeros(len(x)+len(h)-1)
	for n in range(len(y)):
		for k in range(len(h)):
			if (n-k >= 0) and (n-k < len(x)):
				y[n] += h[k] * x[n-k]
	return y

#This function computes the convolution for a given block of data
def lpBlockFilter(h, x, state, printData):
	y = np.zeros(len(x))

	#if(printData):
	#	print("x = ", x, end='\n')
	#	print("h = ", h, end='\n')
	for n in range(len(y)):
		for k in range(len(h)):

			#if (printData and (n==0) and (k<10)):
			#	print("n = ", n, "\tk = ", k, "\tn-k = ", n-k, end='\n')

			if n-k >= 0:									#Using current block audio data i.e. xb for convolution
				y[n] += h[k] * x[n-k]
			#	if (printData and (n==0) and (k<10)):
			#		print("X\ty = ", y[n], "\th = ", h[k], "\tx = ", x[n-k], end='\n\n')
			else:
				y[n] += h[k] * state[n-k+len(state)]		#Using pervious block audio data for convolution
			#	if (printData and (n==0) and (k<10)):
			#		print("STATE\ty = ", y[n], "\th = ", h[k], "\tstate = ", state[n-k+len(state)], end='\n\n')

	#Prepare state for next block
	state = x[len(x)-len(state):len(x)]
	return y, state

#prev_IQ is the last IQ data from previous block in form [I,Q]
def compEffDemod(I, Q, prev_IQ):

	# empty vector to store the demodulated samples
	fm_demod = np.empty(len(I))
	q_sqr = np.square(Q)
	i_sqr = np.square(I)

	# iterate through each of the I and Q pairs
	for k in range(len(I)):

		#Differentiate both I and Q samples
		i_diff = I[k] - prev_IQ[0]
		q_diff = Q[k] - prev_IQ[1]
		fm_numer = ((I[k]*q_diff) - (Q[k]*i_diff))
		fm_denom = (q_sqr[k] + i_sqr[k])

		#Scale the differences
		if(math.isnan(fm_numer/fm_denom)):
			fm_demod[k] = 0.0
		else:
			fm_demod[k] = fm_numer/fm_denom

		# if(k<=2):
		# 	print("k = ", k, end='\n')
		# 	print("prev_IQ =", prev_IQ, end='\n')
		# 	print("I= ",I[k], "Q= ", Q[k], end='\n')
		# 	print("i_sqr= ",i_sqr[k], "q_sqr= ", q_sqr[k], end='\n')
		# 	print("i_diff= ",i_diff, "q_diff= ", q_diff, end='\n')
		# 	print("fm_demod[k] =", fm_demod[k], end='\n\n')

		#Save the state of the current IQ samples to compute the next
		prev_IQ = [I[k], Q[k]]

	#WE NEED TO RETURN THE LAST I AND Q SINCE THOSE ARE WHAT WE USE IN I[K-1]
	return fm_demod, prev_IQ

def fmDemodArctan(I, Q, prev_phase = 0.0):
#
# the default prev_phase phase is assumed to be zero, however
# take note in block processing it must be explicitly controlled

	# empty vector to store the demodulated samples
	fm_demod = np.empty(len(I))

	# iterate through each of the I and Q pairs
	for k in range(len(I)):

		# use the atan2 function (four quadrant version) to detect angle between
		# the imaginary part (quadrature Q) and the real part (in-phase I)
		current_phase = math.atan2(Q[k], I[k])

		# we need to unwrap the angle obtained in radians through arctan2
		# to deal with the case when the change between consecutive angles
		# is greater than Pi radians (unwrap brings it back between -Pi to Pi)
		[prev_phase, current_phase] = np.unwrap([prev_phase, current_phase])

		# take the derivative of the phase
		fm_demod[k] = current_phase - prev_phase

		# save the state of the current phase
		# to compute the next derivative
		prev_phase = current_phase

	# return both the demodulated samples as well as the last phase
	# (the last phase is needed to enable continuity for block processing)
	return fm_demod, prev_phase

# custom function for DFT that can be used by the PSD estimate
def DFT(x):

	# number of samples
	N = len(x)

	# frequency bins
	Xf = np.zeros(N, dtype='complex')

	# iterate through all frequency bins/samples
	for m in range(N):
		for k in range(N):
			Xf[m] += x[k] * cmath.exp(1j * 2 * math.pi * ((-k) * m) / N)

	# return the vector that holds the frequency bins
	return Xf

# custom function to estimate PSD based on the Bartlett method
# this is less accurate than the Welch method from matplotlib
# however, as the visual inspections confirm, the estimate gives
# the user a "reasonably good" view of the power spectrum
def estimatePSD(samples, NFFT, Fs):

	# rename the NFFT argument (notation consistent with matplotlib.psd)
	# to freq_bins (i.e., frequency bins for which we compute the spectrum)
	freq_bins = NFFT
	# frequency increment (or resolution of the frequency bins)
	df = Fs/freq_bins

	# create the frequency vector to be used on the X axis
	# for plotting the PSD on the Y axis (only positive freq)
	freq = np.arange(0, Fs/2, df)

	# design the Hann window used to smoothen the discrete data in order
	# to reduce the spectral leakage after the Fourier transform
	hann = np.empty(freq_bins)
	for i in range(len(hann)):
		hann[i] = pow(math.sin(i*math.pi/freq_bins),2)

	# create an empty list where the PSD for each segment is computed
	psd_list = []

	# samples should be a multiple of frequency bins, so
	# the number of segments used for estimation is an integer
	# note: for this to work you must provide an argument for the
	# number of frequency bins not greater than the number of samples!
	no_segments = int(math.floor(len(samples)/float(freq_bins)))

	# iterate through all the segments
	for k in range(no_segments):

		# apply the hann window (using pointwise multiplication)
		# before computing the Fourier transform on a segment
		windowed_samples = samples[k*freq_bins:(k+1)*freq_bins] * hann

		# compute the Fourier transform using the built-in FFT from numpy
		Xf = np.fft.fft(windowed_samples, freq_bins)

		# note, you can check how MUCH slower is DFT vs FFT by replacing the
		# above function call with the one that is commented below
		#
		# Xf = DFT(windowed_samples)
		#
		# note: the slow impelementation of the Fourier transform is not as
		# critical when computing a static power spectra when troubleshooting
		#
		# note also: time permitting a custom FFT can be implemented

		# since input is real, we keep only the positive half of the spectrum
		# however, we will also add the signal energy of negative frequencies
		# to have a better a more accurate PSD estimate when plotting
		Xf = Xf[0:int(freq_bins/2)] # keep only positive freq bins
		psd_seg = (1/(Fs*freq_bins/2)) * (abs(Xf)**2) # compute signal power
		psd_seg = 2*psd_seg # add the energy from the negative freq bins

		# translate to the decibel (dB) scale
		for i in range(len(psd_seg)):
			psd_seg[i] = 10*math.log10(psd_seg[i])

		# append to the list where PSD for each segment is stored
		# in sequential order (first segment, followed by the second one, ...)
		psd_list.extend(psd_seg)

	# compute the estimate to be returned by the function through averaging
	psd_est = np.zeros(int(freq_bins/2))

	# iterate through all the frequency bins (positive freq only)
	# from all segments and average them (one bin at a time ...)
	for k in range(int(freq_bins/2)):
		# iterate through all the segments
		for l in range(no_segments):
			psd_est[k] += psd_list[k + l*int(freq_bins/2)]
		# compute the estimate for each bin
		psd_est[k] = psd_est[k] / no_segments
	print("psd_est size = ",len(psd_est), end='\n')
	#print("psd_est = ",psd_est, end='\n')

	# the frequency vector and PSD estimate
	return freq, psd_est

# custom function to format the plotting of the PSD
def fmPlotPSD(ax, samples, Fs, height, title):

	x_major_interval = (Fs/12)		# adjust grid lines as needed
	x_minor_interval = (Fs/12)/4
	y_major_interval = 20
	x_epsilon = 1e-3
	x_max = x_epsilon + Fs/2		# adjust x/y range as needed
	x_min = 0
	y_max = 10
	y_min = y_max-100*height
	#ax.psd(samples, NFFT=512, Fs=Fs)
	#
	# below is the custom PSD estimate, which is based on the Bartlett method
	# it less accurate than the PSD from matplotlib, however it is sufficient
	# to help us visualize the power spectra on the acquired/filtered data
	#
	freq, my_psd = estimatePSD(samples, NFFT=512, Fs=Fs)
	ax.plot(freq, my_psd)
	#
	ax.set_xlim([x_min, x_max])
	ax.set_ylim([y_min, y_max])
	ax.set_xticks(np.arange(x_min, x_max, x_major_interval))
	ax.set_xticks(np.arange(x_min, x_max, x_minor_interval), minor=True)
	ax.set_yticks(np.arange(y_min, y_max, y_major_interval))
	ax.grid(which='major', alpha=0.75)
	ax.grid(which='minor', alpha=0.25)
	ax.set_xlabel('Frequency (kHz)')
	ax.set_ylabel('PSD (db/Hz)')
	ax.set_title(title)

if __name__ == "__main__":

	# do nothing when this module is launched on its own
	pass
