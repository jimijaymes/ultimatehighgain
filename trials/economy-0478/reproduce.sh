#!/bin/bash
set -eu
d=$(mktemp -d)
mkdir "$d"/{base,light,linear}
cp trials/economy-0478/* "$d"/
for h in Amp.h Circuits.h JoseClip.h Preamp.h SupplyNetwork.h Tubes.h Vintage.h;do
 git show 018e4dfc14c5d2c1c4a9f0eb2ba59cef78d44d03:"$h" > "$d/base/$h"
 cp "$h" "$d/"
done
cd "$d"
cp base/*.h linear/
cp *.h light/
patch -d linear -p1 < linear.patch
patch -d light -p1 < light.patch
for dir in base . light linear; do
 g++ -O3 -std=c++17 -I"$dir" bench.cpp -o "$dir/b"
done
python inputs.py
bash run.sh
python serial.py
python report.py
echo "$d"
