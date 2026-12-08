#!/bin/bash

traces=( "mixed-1" "mixed-2" "mixed-3" "mixed-4" "mixed-5" "normal-7" "normal-12" )
executable=$1

for trace in "${traces[@]}"
do
    echo "Running $trace"
    ${executable} traces/$trace.csv $2 outputs/optimize_server_pt0_10u/mod_sizes_${trace}.csv &
done
