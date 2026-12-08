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

resource_cost = {1: [2079, 0], 2: [2447, 0], 4: [3494, 0], 8: [5004, 0], 16: [8926, 0]}
total_resources = [487000, 7110]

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

def tune_fifo(trace, mod_sizes, fifo_sizes, f):
    prev_fps = 0
    fifo_sizes[0] = 1
    while prev_fps < TARGET:
        fifo_sizes[0] *= 2

        write_sizes(trace, mod_sizes, fifo_sizes)
        run_3d_rendering(trace)
        latency = extract_latency(trace) / 450E6

        fps = 1 / latency
        print(f"FIFO size {fifo_sizes[0]}: latency={latency}, fps={fps}", file=f, flush=True)

        prev_fps = fps

    upper = fifo_sizes[0]
    lower = fifo_sizes[0] // 2
    while lower + 512 < upper:
        mid = (lower + upper) // 2

        fifo_sizes[0] = mid
        write_sizes(trace, mod_sizes, fifo_sizes)
        run_3d_rendering(trace)
        latency = extract_latency(trace) / 450E6

        fps = 1 / latency
        print(f"FIFO size {fifo_sizes[0]}: latency={latency}, fps={fps}", file=f, flush=True)

        if fps >= TARGET:
            upper = mid
        else:
            lower = mid

    fifo_sizes[0] = upper
    return fifo_sizes[0]

def calculate_resource_cost(mod_sizes, fifo_sizes):
    total_cost = [0, 0]
    total_cost[0] += resource_cost[mod_sizes[0]][0]
    total_cost[1] += resource_cost[mod_sizes[0]][1]

    # Add fifo sizes
    total_cost[1] += math.ceil((24 + 54 * mod_sizes[0]) / 40) * math.ceil(fifo_sizes[0] / 512)

    return [total_cost[0] / total_resources[0], total_cost[1] / total_resources[1]]

# Main function
def optimize(trace_index):
    trace = traces[trace_index]

    # Get current script name and remove .py
    script_name = os.path.basename(__file__)
    script_name = script_name[:script_name.index('.py')]

    # Open file for stdout
    f = open(OUTPUT_DIR + script_name + "_" + trace + "_" + str(int(TARGET)) + '.out', 'w')

    # Set mod_sizes to MAX_SIZES beyond the STAGE for others use old values
    mod_sizes = [1]
    fifo_sizes = [-1]

    prev_fps = 0
    for i in range (7):
        mod_sizes[0] = 2**i

        write_sizes(trace, mod_sizes, fifo_sizes)
        run_3d_rendering(trace)
        latency = extract_latency(trace) / 450E6

        fps = 1 / latency
        print(f"mod_sizes={mod_sizes}, latency={latency}, fps={fps}", file=f, flush=True)

        if fps >= TARGET:
            break

        if fps <= prev_fps:
            print("FPS did not improve, stopping optimization.", file=f)
            mod_sizes[0] = -1
            return [mod_sizes[0]]

        prev_fps = fps

    result = [[mod_sizes[0]]]

    fifo_sizes[0] = tune_fifo(trace, mod_sizes, fifo_sizes, f)
    initial_cost = calculate_resource_cost(mod_sizes, fifo_sizes)
    print(f"Initial resource cost: {initial_cost}", file=f)
    result[0].append(fifo_sizes[0])
    result[0].append(initial_cost)

    mod_sizes[0] = mod_sizes[0] * 2
    fifo_sizes[0] = -1
    write_sizes(trace, mod_sizes, fifo_sizes)
    run_3d_rendering(trace)
    latency = extract_latency(trace) / 450E6

    fps = 1 / latency
    print(f"Doubling module size to {mod_sizes[0]}: latency={latency}, fps={fps}", file=f)
    if fps < TARGET:
        print("Doubling module size did not meet target FPS, stopping optimization.", file=f)
        return result

    fifo_sizes[0] = tune_fifo(trace, mod_sizes, fifo_sizes, f)
    new_cost = calculate_resource_cost(mod_sizes, fifo_sizes)
    print(f"New resource cost: {new_cost}", file=f)
    result.append([mod_sizes[0], fifo_sizes[0], new_cost])

    return result

# Example
# traces = ['input_trace_faas_trace', 'small_tri_trace_faas_trace', 'mixed_8_1', 'mixed_8_2', 'mixed_8_3', 'mixed_8_4', 'mixed_8_8', 'mixed_8_16']
# traces = ['mixed_6_1', 'mixed_6_2', 'mixed_6_3', 'mixed_6_4', 'mixed_6_8', 'mixed_6_12']
traces = ['mixed_5_1', 'mixed_4_5_1', 'mixed_4_5_2', 'mixed_4_5_4', 'mixed_4_5_8', 'mixed_4_5_16', 'mixed_4_5_32', 'mixed_4_5_64', 'mixed_4_5_128', 'input_trace_faas_trace', 'mixed_9_0_1']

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
