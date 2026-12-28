#!/bin/sh
# Runs four examples with the programs of a folder and keeps the results, to compare them between computers with
# tools/compare_results.py. Also for Windows in Git Bash and for the WebAssembly programs in Node.
#    packaging/results.sh <folder with cleed_nsym> <folder for the results>
set -eu
mkdir -p "$2"
programs="$(cd "$1" && pwd)"
results="$(cd "$2" && pwd)"
cd "$(dirname "$0")/../examples/models"
export CLEED_PHASE=../../data/phase
run() { # program, structure, bulk, name of the result
    "$programs/$1" -i "$2" -b "$3" -o "$results/$4.res" > "$results/$4.log" 2>&1 || { cat "$results/$4.log"; exit 1; }
    rm "$results/$4.log"
}
run cleed_nsym nicu/Ni111_Cu.inp nicu/Ni111_Cu.bul nicu
run cleed_nsym nio/Ni111_2x2O.inp nio/Ni111_2x2O.bul nio
run cleed_nsym sier/Si111_Er.inp sier/Si111_Er.bul sier
run cleed_sym sier/Si111_Er.inp sier/Si111_Er_r3.bul sier-sym
