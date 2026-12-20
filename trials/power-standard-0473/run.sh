#!/usr/bin/env bash
set -eu
here=$(cd "$(dirname "$0")" && pwd)
cd "$here/../.."
d=$(mktemp -d)
echo "Output directory $d"
cp ./*.h "$d/"
cp "$here"/*.cpp "$d/"
cd "$d"
mkdir detailed
cp *.h detail.cpp detailed/
(cd detailed && patch -p1 < "$here/detail.patch" && g++ -O3 -std=c++17 detail.cpp -o detail && ./detail >detail.bin 2>detail.log && python3 "$here/detail.py" >detail.txt)
patch -p1 < "$here/power.patch"
mkdir refine
cp *.h power.cpp refine/
(cd refine && patch -p1 < "$here/refine.patch")
build_run() {
 g++ -O3 -std=c++17 "$1.cpp" -o "$1"
 "./$1" >power.dat
}
build_run power
(cd refine && build_run power)
patch -p1 < "$here/standard.patch"
g++ -O3 -std=c++17 standard.cpp -o standard
./standard >std.bin 2>std.log
mkdir combined
cp refine/*.h combined/
cp Preamp.h combo.cpp combined/
(cd combined && g++ -O3 -std=c++17 combo.cpp -o combo && ./combo >combo.bin 2>combo.log)
python3 "$here/analyse.py"
python3 "$here/stdstats.py" >std.txt
python3 "$here/combo.py" >combo.txt
