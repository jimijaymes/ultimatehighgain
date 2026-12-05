# Invariant waveform regression — 2026-12-05

Run 47507852427 and Windows VST3 build 47507852452 succeeded, head f9d027b14722ccea9c3d09e3b4bfc58313d9ce8a. Downloaded all ten ZIP artifacts; 1,584 unique matched conditions per variant (4,752 rows), keyed by model, modern, mode, rate, hz, drive, burst_ms. Hashes compared as strings to avoid integer precision loss.

Both historical and additional-cache variants have zero waveform hash mismatches against approved reference, including burst conditions. Max absolute differences in DC, RMS, fundamental, THD, nonharmonic, signed fundamental cosine/sine and peak are all zero. All finite flags are 1.

Mean CPU ns/sample: old 12259.9695, reference 11163.2602, cache 11190.3541. Mean wall ns/sample: old 12259.2011, reference 11164.4725, cache 11189.9068. Single repetition waveform run does not reproduce earlier 3.64% additional CPU saving; cache is 0.24% slower here. Do not treat this as a definitive timing regression or adopt without approval. Repeat matched timing with interleaved variant order if needed. Hash equality is not a raw waveform trace or complete recovery analysis. Pipeline remains outstanding. No production DSP change.
