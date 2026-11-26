#!/bin/bash
best() {
  local name="$1"; shift
  local mb=9999999
  for k in 1 2 3; do
    t0=$(date +%s%N)
    "$@" >/dev/null 2>&1
    t1=$(date +%s%N)
    ms=$(( (t1-t0)/1000000 ))
    [ $ms -lt $mb ] && mb=$ms
  done
  printf "%-12s %6d.%03d\n" "$name" $((mb/1000)) $((mb%1000))
}
echo "--- arith (20M итераций, (acc+i)%1e6-серия) ---"
best "Lu(native)"  ./arith_n
best "Lu(C+gcc)"   ./arith_c
best "C(gcc -O2)"  ./arith_cc
best "Rust(-O)"    ./arith_rs
best "Go"          ./arith_g
best "Node"        node arith.js
best "Ruby"        ruby arith.rb
best "Python3"     python3 arith.py
echo
echo "--- fib(30), рекурсия ---"
best "Lu(native)"  bash -c "echo 30 | ./fib_n"
best "Lu(C+gcc)"   bash -c "echo 30 | ./fib_c"
best "C(gcc -O2)"  ./fib_cc 30
best "Rust(-O)"    ./fib_rs 30
best "Go"          ./fib_g 30
best "Node"        node fib.js 30
best "Ruby"        ruby fib.rb 30
best "Python3"     python3 fib.py 30
echo
echo "--- mem: 5M int64, fill+sum ---"
best "Lu(native)"  ./mem_n
best "Lu(C+gcc)"   ./mem_c
best "C(gcc -O2)"  ./mem_cc
best "Rust(-O)"    ./mem_rs
best "Go"          ./mem_g
best "Node"        node mem.js
best "Ruby"        ruby mem.rb
best "Python3"     python3 mem.py
