# Write mod_sizes.csv, run build/pigasus_server_opt and extract dropping numbers from json file

import os
import json
import csv
import math

# Multiprocessing
from multiprocessing import Pool

FLIT = "_flit"
# FLIT = ""
RELATIVE_MODULE_COST = 500
OUTPUT_DIR = 'outputs/optimize_paper_example/cost_' + str(RELATIVE_MODULE_COST) + '/'
MAX_SIZES = [[2] * 1] * 3
memo = [{}] * 3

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

def resource_usage(mod_sizes, fifo_sizes):
    return sum([mod_sizes[i] * RELATIVE_MODULE_COST + fifo_sizes[i] for i in range(len(mod_sizes))])

# Run build/pigasus_server_opt
def run_paper_example(trace, num_stages):
    # Redirect output and stderr to /dev/null
    # print('build/pigasus_fccm traces/' + trace + '.csv ' + str(num_stages) + ' ' + OUTPUT_DIR + 'mod_sizes_' + trace + '.csv')
    os.system('build/paper_example traces/paper_example/' + trace + '.csv ' + OUTPUT_DIR + 'mod_sizes_' + trace + '.csv ' + OUTPUT_DIR + 'fifo_sizes_' + trace + '.csv > /dev/null 2>&1')

# Extract dropping numbers from json file
def extract_dropping_numbers(trace):
    with open('outputs/paper_example/' + trace + '/stats.json') as f:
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
    fifo_names = ['flit_fifo']
    max_occupancies = [0] * len(fifo_names)
    with open('outputs/paper_example/' + trace + '/stats.json') as f:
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

    SIM_NUM_MODULES = [6] * 1

    # Get current script name and remove .py
    script_name = os.path.basename(__file__)
    script_name = script_name[:script_name.index('.py')]

    # Open file for stdout
    f = open(OUTPUT_DIR + script_name + "_" + trace + '.out', 'w')

    # Create mod_sizes
    mod_sizes = MAX_SIZES[trace_index]

    # First find worst case module size
    fifo_sizes = [1]*1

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
                run_paper_example(trace, SIM_NUM_MODULES[i])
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
            run_paper_example(trace, SIM_NUM_MODULES[i])
            drop_rate = extract_dropping_numbers(trace)
            memo[trace_index][tuple(mod_sizes)] = drop_rate
            print(mod_sizes, drop_rate, upper, lower, file=f)
            f.flush()
            if drop_rate > 0:
                lower = mod_sizes[i]
            else:
                upper = mod_sizes[i]

        mod_sizes[i] = upper

    # Worst case module sizes found
    upper = mod_sizes[0]
    lower = 0

    # Set FIFO sizes to max
    fifo_sizes = [-1]*1

    write_sizes(trace, mod_sizes, fifo_sizes)
    run_paper_example(trace, SIM_NUM_MODULES[-1])
    drop_rate = extract_dropping_numbers(trace)
    print(mod_sizes, drop_rate, file=f)

    # Get fifo max occupancies
    max_occupancies = fifo_max_occupancy(trace)
    print('FIFO max occupancies at max module size:', max_occupancies, file=f)
    prev_resource_usage = resource_usage(mod_sizes, max_occupancies)
    print('Resource usage at max module size:', prev_resource_usage, file=f)

    while (upper - lower) > 0.10001:
        # Round to 1 decimal place
        mod_sizes[i] = round((lower + upper) / 2 * 10, 0) / 10
        write_sizes(trace, mod_sizes, fifo_sizes)
        run_paper_example(trace, SIM_NUM_MODULES[i])
        drop_rate = extract_dropping_numbers(trace)
        print(mod_sizes, drop_rate, upper, lower, file=f)
        f.flush()
        if drop_rate > 0:
            print("Error: Drop rate still > 0", file=f)
            exit(1)

        max_occupancies = fifo_max_occupancy(trace)
        current_resource_usage = resource_usage(mod_sizes, max_occupancies)
        print('FIFO max occupancies at mod sizes', mod_sizes, ':', max_occupancies, file=f)
        print('Resource usage at mod sizes', mod_sizes, ':', current_resource_usage, file=f)

        if current_resource_usage < prev_resource_usage:
            prev_resource_usage = current_resource_usage
            upper = mod_sizes[i]
        else:
            lower = mod_sizes[i]

    mod_sizes[i] = upper
    print('Chosen module sizes:', mod_sizes, file=f)
    write_sizes(trace, mod_sizes, fifo_sizes)
    run_paper_example(trace, SIM_NUM_MODULES[-1])

    # Get fifo max occupancies
    max_occupancies = fifo_max_occupancy(trace)
    print('FIFO max occupancies at chosen module size:', max_occupancies, file=f)
    chosen_resource_usage = resource_usage(mod_sizes, max_occupancies)
    print('Resource usage at chosen module size:', chosen_resource_usage, file=f)
    f.close()

    return [mod_sizes, max_occupancies]

# Example
mod_sizes = [1,
             1, 1, 1, 1, 1, 1, 1, 1,
             1,
             1,
             1]
traces = ['1', '10', '1_half']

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
