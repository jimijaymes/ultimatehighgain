# Supply RC kernel validation — 2026-12-22
Run 51007794595, tested commit 2b614859d2db364e010af86de4c5593bbbe1e806. Downloaded and extracted CSV artifacts 17526130051 (Windows) and 17525313317 (Ubuntu).

| Rate Hz | Windows transient max error V | Ubuntu transient max error V |
|---:|---:|---:|
|48000|2.8990143619012088e-11|2.8421709430404007e-11|
|192000|1.1175416148034856e-10|1.0311396181350574e-10|
|768000|2.9297098080860451e-10|1.0760459190350957e-10|

All six cases converge to 444, 440, 435 V within 4.35e-8 V. These are synthetic kernel tests only, not amplifier idle rails or CPU benchmarks. No production promotion justified yet. Next gate: actual stage current integration and calibrated amplifier A/B tests.
