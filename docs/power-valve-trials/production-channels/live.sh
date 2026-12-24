set -e
g++ -std=c++17 -O3 -pthread -I st -DUHG_SIMD_FIR=1 harness/live.cpp -o st/live &
a=$!
g++ -std=c++17 -O3 -pthread -I rack -DTRIDENT harness/live.cpp -o rack/live &
b=$!
wait $a;wait $b
taskset -c 2,3,4 st/live > st/times.csv
taskset -c 2,3,4 rack/live > rack/times.csv
