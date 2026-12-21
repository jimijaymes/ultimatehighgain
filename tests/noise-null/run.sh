#!/usr/bin/env bash
set -eu
here=$(cd "$(dirname "$0")" && pwd)
cd "$here/../.."
d=$(mktemp -d)
echo "$d"
mkdir "$d/old" "$d/prod"
git archive "${1:-881ccb09}" -- '*.h' | tar -x -C "$d/old"
git archive "${2:-1c2a4b73}" -- '*.h' | tar -x -C "$d/prod"
cd "$d"
python3 "$here/noise.py"
for v in old prod;do
 g++ -std=c++17 -O3 -I"$v" "$here/noise.cpp" -o "$v/noise"
 "$v/noise" >"$v/noise.bin" 2>"$v/limits"
done
python3 "$here/null.py"
