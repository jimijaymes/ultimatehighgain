#!/bin/bash
set -e
for v in "$@";do
 g++ -std=c++17 -pthread -O3 -ffp-contract=off -I"$v" harness/inter.cpp -o "$v/inter" >"$v/inter.log" 2>&1 &
done
wait
python inter.py "$@"
