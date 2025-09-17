#!/usr/bin/bash

mkdir -p dataset
cd dataset

FILE="uf20-91.tar.gz uf50-218.tar.gz uuf50-218.tar.gz uf75-325.tar.gz uuf75-325.tar.gz uf100-430.tar.gz uuf100-430.tar.gz"

for x in $FILE
do
    wget https://www.cs.ubc.ca/~hoos/SATLIB/Benchmarks/SAT/RND3SAT/$x
done

for x in $FILE
do
    mkdir -p ${x%%.*}
    tar -xvf $x -C ${x%%.*} --transform='s/.*\///'
done
