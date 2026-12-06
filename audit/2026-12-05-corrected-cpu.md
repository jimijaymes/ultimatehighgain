# Corrected Windows CPU benchmark

Authorized baseline: 0e063a6ace966223e7df86d9e291d983c9c521ec. Historical comparator: 51f1db909bd004641e8905c594af2d6faf49727a.

Prior audit reports (not independently re-extracted in this commit): [benchmark 47558529490](https://github.com/jimijaymes/ultimatehighgain/actions/runs/47558529490), [build 47558529454](https://github.com/jimijaymes/ultimatehighgain/actions/runs/47558529454). 28,512 measurements, 1,584 conditions, six repetitions. Process CPU us/sample: historical 12.420, approved 11.369, additional caching 11.305. Wall us/sample: 12.494, 11.430, 11.382. Additional caching therefore saves approximately 0.56% process CPU and 0.42% wall time. About 11% of individual CPU measurements reportedly quantized to zero; aggregate longer timing intervals before drawing strong conclusions. Previous std::clock MSVC benchmark was elapsed time, not independent CPU time.

Reported matched fundamental, THD, nonharmonic distortion, RMS and DC differences zero; no nonfinite outputs. This does not establish signed response or overload recovery equivalence. Additional caching remains experimental pending approval. Do not repeat rejected paired plate voltage SIMD. Prior nonlinear emission and screen SIMD trials were not recommended globally.

Outstanding: two-thread internal-voltage pipeline with 16/32/64/128 host-sample buffers, independent state ownership, same-sample power feedback, unchanged oversampling and supply integration, latency alignment and deadline/CPU measurements. No production DSP change authorized by this note.
