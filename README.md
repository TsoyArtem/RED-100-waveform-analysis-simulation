Reads CSV-like txt files from an oscilloscope, calculates physical properties of the signal, builds distributions, THistograms, TGraphs and simulates the signals to compare with the real ones.

simulation.cpp processes oscilloscope measurements, extracts signal characteristics and physical parameters, and visualizes voltage waveforms. Monte Carlo simulations were implemented using Gaussian random distributions to study signal amplitude distributions.

Pulse_analysis.cpp identifies individual pulses in oscilloscope waveforms and calculate their physical characteristics, including amplitude(in mV), area(in nV*s), baseline(voltage offset, in mV), noise(from electronics, in mV), and full width at half maximum (FWHM, in s). It implements automated pulse detection, waveform visualization, and storage of extracted measurements in ROOT TTrees for further statistical analysis.

!!!Important!!! CERN ROOT Framework required. Official source: https://root.cern/

Note: Developed in 2023–2024 as part of my Bachelor's thesis in collaboration with the MEPhI Interdepartmental Laboratory of Experimental Nuclear Physics.
