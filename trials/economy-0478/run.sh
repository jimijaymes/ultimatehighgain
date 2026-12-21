set -e
for v in base/b:0:old linear/b:0:lin ./b:0:pair ./b:1:light0 light/b:1:light1 ./b:2:std ./b:3:max; do
 IFS=: read -r exe mode name <<< "$v"
 "$exe" "$mode" < in.bin > "$name.bin" 2>"$name.csv" &
done
wait
wc -l *.csv
