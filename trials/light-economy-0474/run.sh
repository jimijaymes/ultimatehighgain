#!/usr/bin/env bash
set -eu
here=$(cd "$(dirname "$0")" && pwd)
cd "$here/../.."
for name in fast quad; do
 d=$(mktemp -d)
 echo "$name $d"
 cp ./*.h "$here/bench.cpp" "$d/"
 (cd "$d"; patch -p1 < "$here/$name.patch"; g++ -O3 -std=c++17 bench.cpp -o bench; ./bench >raw 2>log; python3 "$here/report.py")
done
