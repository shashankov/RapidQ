#!/bin/bash

if [ $# -lt 2 ]; then
    echo "Usage: $0 <executable> <num_stages> [mod_sizes_dir]"
    exit 1
fi

traces=( "mixed-1" "mixed-2" "mixed-3" "mixed-4" "mixed-5" "normal-7" "normal-12" )
executable=$1
mod_sizes_dir="${3:-outputs/optimize_server_pt0_10u}"
if [ ! -d "$mod_sizes_dir" ] && [ -d "outputs_old/optimize_server_pt0_10u" ]; then
    mod_sizes_dir="outputs_old/optimize_server_pt0_10u"
fi

for trace in "${traces[@]}"
do
    echo "Running $trace"
    ${executable} traces/$trace.csv $2 "${mod_sizes_dir}/mod_sizes_${trace}.csv" &
done
