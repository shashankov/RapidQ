# Write mod_sizes.csv, run build/pigasus_server_opt and extract dropping numbers from json file

import os
import json
import csv
import math

# Multiprocessing
from multiprocessing import Pool

FLIT = "_flit"
# FLIT = ""
FIFO_SIZE = 1
OUTPUT_DIR = 'outputs/optimize_pigasus' + FLIT + '/fifo_' + str(FIFO_SIZE) + '/'
MAX_SIZES = [[2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 2]] * 7
memo = [{}] * 7

# Write mod_sizes.csv
def write_sizes(trace, mod_sizes, fifo_sizes):
    with open(OUTPUT_DIR + 'mod_sizes_' + trace + '.csv', 'w') as f:
        writer = csv.writer(f)
        for size in mod_sizes:
            writer.writerow([size])

    with open(OUTPUT_DIR + 'fifo_sizes_' + trace + '.csv', 'w') as f:
        writer = csv.writer(f)
        for size in fifo_sizes:
            writer.writerow([size])

# Run build/pigasus_server_opt
def run_pigasus(trace, num_stages):
    # Redirect output and stderr to /dev/null
    # print('build/pigasus_fccm traces/' + trace + '.csv ' + str(num_stages) + ' ' + OUTPUT_DIR + 'mod_sizes_' + trace + '.csv')
    os.system('build/pigasus_fccm' + FLIT + ' traces/' + trace + '.csv ' + str(num_stages) + ' ' + OUTPUT_DIR + 'mod_sizes_' + trace + '.csv ' + OUTPUT_DIR + 'fifo_sizes_' + trace + '.csv > /dev/null 2>&1')

# Extract dropping numbers from json file
def extract_dropping_numbers(trace):
    with open('outputs/pigasus_fccm' + FLIT + '/' + trace + '/stats.json') as f:
        data = json.load(f)
        modules = data['modules']

        # Find module with name top.initiator
        for module in modules:
            if module['name'] == 'top.initiator':
                # In counters find the one with name drop_rate
                for counter in module['counters']:
                    if counter['name'] == 'drop_rate':
                        # Find stats of name count
                        for stat in counter['stats']:
                            if stat['type'] == 'count':
                                return stat['value']

def fifo_max_occupancy(trace):
    fifo_names = ['fpm_flit_fifo', 'fpm_widelen_fifo', 'fpm_len_fifo', 'pg_rule_fifo', 'nfpm_flit_fifo', 'nfpm_rule_fifo', 'nfpm_fingerprint_fifo']
    max_occupancies = [0] * len(fifo_names)
    with open('outputs/pigasus_fccm' + FLIT + '/' + trace + '/stats.json') as f:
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

    # SIM_NUM_MODULES = [1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 4, 5]
    SIM_NUM_MODULES = [5] * 12

    # Get current script name and remove .py
    script_name = os.path.basename(__file__)
    script_name = script_name[:script_name.index('.py')]

    # Open file for stdout
    f = open(OUTPUT_DIR + script_name + "_" + trace + '.out', 'w')

    # Create mod_sizes
    mod_sizes = MAX_SIZES[trace_index]
    # fifo_sizes = [-1, -1, -1, -1, -1, -1, -1, -1]
    fifo_sizes = [FIFO_SIZE]*8
    # fifo_sizes[1] = -1

    for i in range(len(mod_sizes)):
        mod_sizes[i] = MAX_SIZES[trace_index][i]
        lower = 0.1
        upper = 0.1
        while True:
            if tuple(mod_sizes) in memo[trace_index]:
                drop_rate = memo[trace_index][tuple(mod_sizes)]
                print('[Memoized]', file=f)
            else:
                write_sizes(trace, mod_sizes, fifo_sizes)
                run_pigasus(trace, SIM_NUM_MODULES[i])
                drop_rate = extract_dropping_numbers(trace)
                memo[trace_index][tuple(mod_sizes)] = drop_rate
            print(mod_sizes, drop_rate, file=f)
            f.flush()
            if drop_rate > 0:
                lower = mod_sizes[i]
                upper = mod_sizes[i] * 2
                break
            if mod_sizes[i] == 0.1:
                lower = upper = 0.1
                break
            mod_sizes[i] = max(0.1, mod_sizes[i] / 2)

        while (upper - lower) > 0.10001:
            # Round to 1 decimal place
            mod_sizes[i] = round((lower + upper) / 2 * 10, 0) / 10
            write_sizes(trace, mod_sizes, fifo_sizes)
            run_pigasus(trace, SIM_NUM_MODULES[i])
            drop_rate = extract_dropping_numbers(trace)
            memo[trace_index][tuple(mod_sizes)] = drop_rate
            print(mod_sizes, drop_rate, upper, lower, file=f)
            f.flush()
            if drop_rate > 0:
                lower = mod_sizes[i]
            else:
                upper = mod_sizes[i]

        mod_sizes[i] = upper

    # Run one final time to confirm
    write_sizes(trace, mod_sizes, fifo_sizes)
    run_pigasus(trace, SIM_NUM_MODULES[-1])
    drop_rate = extract_dropping_numbers(trace)
    print(mod_sizes, drop_rate, file=f)

    # Get fifo max occupancies
    max_occupancies = fifo_max_occupancy(trace)
    print('FIFO max occupancies:', max_occupancies, file=f)
    f.close()

    return mod_sizes

# Example
mod_sizes = [1,
             1, 1, 1, 1, 1, 1, 1, 1,
             1,
             1,
             1]
traces = ['mixed-1', 'mixed-2', 'mixed-3', 'mixed-4', 'mixed-5', 'normal-7', 'normal-12']
# traces = ['mixed-2']
trace = 'normal-12'

# Get current script name and remove .py
script_name = os.path.basename(__file__)
script_name = script_name[:script_name.index('.py')]

os.makedirs(OUTPUT_DIR, exist_ok=True)

pool = Pool(processes=7)
# Run optimize for each trace and store results
results = pool.map(optimize, range(len(traces)))
pool.close()
MAX_SIZES = results

# Print results in csv format
with open(OUTPUT_DIR + 'results_' + script_name + '.csv', 'w') as f:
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
