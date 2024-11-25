#!/bin/bash

traces=( "mixed-1" "mixed-2" "mixed-3" "mixed-4" "mixed-5" "normal-7" "normal-12" )
executable=$1

for trace in "${traces[@]}"
do
    echo "Running $trace"
    build/${executable} traces/$trace.csv &
done
