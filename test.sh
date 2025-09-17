#!/usr/bin/bash
#set -x

FILE="uf20-91.tar.gz uf50-218.tar.gz uuf50-218.tar.gz uf75-325.tar.gz uuf75-325.tar.gz uf100-430.tar.gz uuf100-430.tar.gz"

function small_test_dataset(){
    data_dir=${1%%.*}
    valid_output="$(if [[ "$data_dir" == uf* ]]; then echo "SAT"; else echo "UNSAT"; fi)"
    for params in {--seq,--jw,--vsids}" "{--no-restart,--geometric,--luby}" "{--adj,--watch}" "{--no-learning,"--first-uip --no-delete","--first-uip --delete"}" --minimal"
    do
        echo $params
        for f in "dataset/$data_dir/"*.cnf
        do
            output=$(./sat_solver $params $f)
            if [ "$output" == "$valid_output" ]
            then
                printf "."
            else
                printf "W"
            fi
        done
        echo ""
    done
}

for dir in $FILE
do
    echo "#### $dir"
    small_test_dataset "$dir"
done
