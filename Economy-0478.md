# Economy output stage in 0.4.78

Economy now uses the single-pass push-pull trial from ef08daff for EL34, 6L6, EL84 and KT77. KT88 keeps the linear source. The direct bench and PI-only routes retain their prior behaviour. Light, Standard and Max retain their detailed solves.

Each feedback evaluation reuses the existing grid coupling, transformer, reactive load, bias and reservoir updates. The shared tube law supplies current and local slopes at the resting plate voltage. One screen correction and a linearised primary load line replace the nested iteration. A soft knee starts at 75% of estimated swing. The approximate supply currents can diverge from the voltage-limited load under overload. This is a behavioural model.

Against 018e4dfc at 48 kHz and 1x, 42 power-only tests across six native models improved median RMS residual relative to Standard from -10.63 to -23.35 dB. The seeded 80 Hz to 6 kHz white noise subset improved from -5.09 to -15.69 dB. Two feedback searches reached the cap in 1,032,192 samples. The original trial measured under 0.9 mV fallback error. The guarded feedback search reduces evaluations on closed-loop amps. Open-loop amps pay the extra tube cost without that saving.

Run the economy_power CTest for 111 native and KT77 cases including overload recovery, full processing, three loads and 44.1/48/96 kHz. See trial/economy-light-0478 for separate experimental Light and feedback-only comparisons. Linux DSP tests do not establish Windows host CPU or listening quality.

The existing full_amp_stability test reported three model 0 preamp rail control mismatches on both the baseline and the candidate. The preamp supply controls are unchanged.
