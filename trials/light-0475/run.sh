#!/usr/bin/env bash
set -eu
here=$(cd "$(dirname "$0")" && pwd)
cd "$here/../.."
d=$(mktemp -d)
mkdir "$d/lite"
cp ./*.h "$here/light.cpp" "$d/lite/"
cd "$d/lite"
patch -p1 < "$here/light.patch"
g++ -std=c++17 -O3 light.cpp -o test
./test >raw 2>log
cd "$d"
python3 "$here/compare.py" light
