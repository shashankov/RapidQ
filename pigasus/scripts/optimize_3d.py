# Write mod_sizes.csv, run build/pigasus_server_opt and extract dropping numbers from json file

import os
import json
import csv
import math

# Multiprocessing
from multiprocessing import Pool

TARGET = 144 #fps
OUTPUT_DIR = 'outputs/optimize_3d/'
MAX_SIZES = [[2] * 1] * 3

# Write mod_sizes.csv
def write_sizes(trace, mod_sizes, fifo_sizes):
    with open(OUTPUT_DIR + 'mod_sizes_' + trace + '.csv', 'w') as f:
        writer = csv.writer(f)
        for size in mod_sizes:
            writer.writerow([int(size)])

    with open(OUTPUT_DIR + 'fifo_sizes_' + trace + '.csv', 'w') as f:
        writer = csv.writer(f)
        for size in fifo_sizes:
            writer.writerow([int(size)])

# Run build/3d_rendering
def run_3d_rendering(trace):
    mod_sizes_file = OUTPUT_DIR + 'mod_sizes_' + trace + '.csv'
    fifo_sizes_file = OUTPUT_DIR + 'fifo_sizes_' + trace + '.csv'
    # Redirect output and stderr to /dev/null
    os.system('build/3d_rendering traces/3d_rendering/' + trace + '.csv ' + mod_sizes_file + ' ' + fifo_sizes_file + ' > /dev/null 2>&1')

# Extract latency numbers from json file
def extract_latency(trace):
    with open('outputs/3d_rendering/' + trace + '/stats.json') as f:
        data = json.load(f)
        modules = data['modules']

        throughput = 0
        count = 0
        for module in modules:
            if '.initiator' in module['name']:
                for counter in module['counters']:
                    if counter['name'] == 'throughput':
                        for stat in counter['stats']:
                            if stat['type'] == 'throughput':
                                if stat['modifier'] == 'none':
                                    throughput = stat['value']
                            elif stat['type'] == 'count':
                                if stat['modifier'] == 'none':
                                    count = stat['value']

        return count / throughput

def fifo_max_occupancy(trace):
    fifo_names = ['zculling_fifo']
    max_occupancies = [0] * len(fifo_names)
    with open('outputs/3d_rendering/' + trace + '/stats.json') as f:
        data = json.load(f)
        modules = data['modules']
        for module in modules:
            for i in range(len(fifo_names)):
                fifo_name = fifo_names[i]
                if fifo_name in module['name']:
                    for counter in module['counters']:
                        if counter['name'] == 'max_occupancy':
                            for stat in counter['stats']:
                                if stat['type'] == 'max':
                                    max_occupancies[i] = max(max_occupancies[i], stat['value'])
        return max_occupancies

# Main function
def optimize(trace_index):
    trace = traces[trace_index]

    # Get current script name and remove .py
    script_name = os.path.basename(__file__)
    script_name = script_name[:script_name.index('.py')]

    # Open file for stdout
    f = open(OUTPUT_DIR + script_name + "_" + trace + "_" + str(int(TARGET)) + '.out', 'w')

    # Set mod_sizes to MAX_SIZES beyond the STAGE for others use old values
    mod_sizes = [128]
    fifo_sizes = [2]

    prev_fps = 0
    while mod_sizes[0] >= 1:
        mod_sizes[0] = mod_sizes[0] // 2

        write_sizes(trace, mod_sizes, fifo_sizes)
        run_3d_rendering(trace)
        latency = extract_latency(trace) / 450E6
        max_occupancy = fifo_max_occupancy(trace)

        fps = 1 / latency
        print(f"mod_sizes={mod_sizes}, max_occupancy={max_occupancy}, latency={latency}, fps={fps}", file=f, flush=True)

        if fps < TARGET and prev_fps > fps:
            break

        prev_fps = fps

    mod_sizes[0] = mod_sizes[0] * 2
    result = [mod_sizes[0]]
    if (mod_sizes[0] > 64):
        return result

    mod_sizes[0] = mod_sizes[0] * 2
    fifo_sizes[0] = -1

    while prev_fps > TARGET:
        mod_sizes[0] = mod_sizes[0] // 2

        write_sizes(trace, mod_sizes, fifo_sizes)
        run_3d_rendering(trace)
        latency = extract_latency(trace) / 450E6
        max_occupancy = fifo_max_occupancy(trace)

        fps = 1 / latency
        print(f"mod_sizes={mod_sizes}, max_occupancy={max_occupancy}, latency={latency}, fps={fps}", file=f, flush=True)

        prev_fps = fps
    result.append([mod_sizes[0], max_occupancy[0]])

    return result

# Example
traces = ['input_trace_faas_trace', 'small_tri_trace_faas_trace', 'mixed_8_1', 'mixed_8_2', 'mixed_8_4', 'mixed_8_8', 'mixed_10_10', 'mixed_10_20', 'mixed_10_5']

# Get current script name and remove .py
script_name = os.path.basename(__file__)
script_name = script_name[:script_name.index('.py')]

os.makedirs(OUTPUT_DIR, exist_ok=True)

pool = Pool()
# Run optimize for each trace and store results
results = pool.map(optimize, range(len(traces)))
pool.close()
MAX_SIZES = results
print("Max sizes:", MAX_SIZES)

# Print results in csv format
with open(OUTPUT_DIR + 'results_' + str(int(TARGET)) + '_' + script_name + '.csv', 'w') as f:
    for i in range(len(traces)):
        # Results is a list of lists
        print(traces[i], file=f, end=',')
        for result in results[i]:
            print(result, file=f, end=',')
        print(file=f)

# write_mod_sizes(trace, mod_sizes)
# run_pigasus_server_opt(trace, 6)
# drop_rate = extract_dropping_numbers(trace)
# print(mod_sizes, drop_rate)

# print(optimize(trace,acceptable_values))
