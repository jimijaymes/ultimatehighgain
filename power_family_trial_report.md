# Shared coupled power-tube current-law experiment (not approved)
Production control: 6c8abf47dc9b6edf8fdfe1815ce73d28528355ee; trial parent 82a3a4db42c0365b22655c70c8e74c63f4805fb5 (optimized EL34). User requested extrapolation across other supported tube types. No production promotion, GUI profile changes, circuit component tweaks, or randomized mismatch/failure model.
 
## Calibration
All five tube types now enter the same implicit screen-voltage solve, analytical primary load-line derivative and safeguarded same-sample feedback iteration. EL34 coefficients remain unchanged. EL84 uses the pentode partition curve. 6L6GC/KT77/KT88 use a provisional beam-tube quadratic knee in Va/Vg2, with independent fitted coefficients. This is a family extrapolation, not a complete measured curve fit: no raw 3D curve traces, no real amplifier distortion measurement. The beam knee shape is an assumption, regularized during sparse fit.
 
Primary numeric sources: Mullard EL84 https://www.worldradiohistory.com/Archive-Company-Publications/Mulllard-Outlook/Mullard-5-Valve-10-watt-amplifier.pdf p61–62; RCA 6L6GC https://www.robkalmeijer.nl/techniek/electronica/datasheets/6/6l6gc.pdf pp2,4; JJ KT77 https://www.drtube.com/datasheets/kt77-jj2005.pdf (250V anchor), GEC KT77 https://frank.pocnet.net/sheets/084/k/KT77_GEC.pdf p2 (lower-weight high-voltage total-current nominal points of a different brand); GEC KT88 https://keith-snook.info/valve-data/KT88%20GEC%20Data.pdf pp2–3 and JJ https://www.drtube.com/datasheets/kt88-jj2003.pdf (140mA anchor, screen max 7mA; nominal 3mA retained from prior model due ambiguous GEC scan). Fit script and output included. EL84 cathode-bias target inferred from shared Rk and total cathode current. Manufacturer-mixed KT77/KT88 are deliberately not called JJ or GEC profiles. KT88 current fit high-voltage deviations up to around 30%, KT77 cross-brand total-current deviations around 35%, EL84 300V point around 16%, 6L6GC high-voltage points around 15% and screen-current deviations larger. These need further real curve fitting before release. No artificial normalization of circuit gain.
 
## Numerical validation
94,536 per tube, total 472,680 screen-load solves, 0–1000V plate, 50–650V bus, -80 to +5V grid, 100/470/1000/2200 ohm. Direct formula and 42-step screen bisection reference. Zero failures >1.01mV; actual maximum residual <0.1uV, maximum plate deviation 0.542uA, screen deviation 0.423uA, voltage deviation <0.089mV. Tests validate numerical approximation to the current law, not physical device accuracy.
 
118 matched-control audio cases per implementation: all 11 power circuit enums and KT77 in Gold, 1kHz 4 drive levels, representative 100/4000Hz and economy/max, 1x and 2x, full and power paths, IMD and transient-integral checks. Full paths are representative UHG preamp/power pairings (British Diamond stock preamp paired with AC30 power, not asserted exact AC30 replica). All finite. Max primary residual <10uV; max screen residual <0.1uV new. Baseline feedback exhaustion 75 measured samples vs 19 trial (17 in full, 16 KT77 at quiet input 2x); not fully release-ready. Economy retains approximate linear load with revised bias normalization. 
15 additional independently level-matched 1kHz power-only cases measured at 0.05/0.15/0.20 normalized output fundamental amplitude, not speaker watts or hardware audio. All matched within 0.00003 absolute. At target 0.15 old/new THD: EL34 Gold 4.142/1.920%, EL84 AC30 2.852/5.242%, 6L6GC 5150 2.399/1.240%, KT88 VHT 1.240/1.239%, KT77 Gold 3.800/2.670%. At target 0.20: 3.120/2.811%, 10.405/9.204%, 1.668/1.746%, 1.470/1.723%, 2.832/2.044%. 6L6GC 5150 at 4V same-drive IMD 2.006/1.107% and peak total screen 70.682/143.391mA; VHT KT88 0.485/1.890% IMD and reduced gain. Increased screen surge in new profiles is provisional until checked against low-plate screen curves. No listening or hardware measurement performed.
 
## CPU
No-FFT, 8192 samples, 64-sample block timing, 48 kHz, 173+997Hz input. 66 matched cases per variant, all 11 power routes plus KT77 swap, 30 full-chain cases across five representative pairings. Repeated serial passes after other jobs ceased (rounds 4–6), per-case median across repeats, grouped median ratios. Not a JUCE/DAW benchmark, no 8x real-time load validation. See CSV and summary. Some open-loop stage block tails may be slower. 

Median timing ratios (new/production) and p99 block ratios:

                 CPU_ratio  p99_ratio
model tube path                      
0     0    0         0.406      0.361
           1         0.665      0.727
      4    0         0.381      0.425
           1         0.741      0.837
1     2    0         0.584      0.577
           1         0.824      0.932
2     2    0         0.663      0.617
3     2    0         1.034      1.077
4     3    0         0.766      0.628
           1         0.766      0.645
5     2    0         0.659      0.766
6     1    0         1.022      0.875
7     1    0         0.987      0.876
           1         1.002      1.057
8     0    0         0.948      0.805
9     2    0         0.854      0.920
10    0    0         1.216      1.049

All cases 0.783; full 0.762; power 0.844.
