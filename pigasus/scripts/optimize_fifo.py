# Write fifo_sizes.csv, run build/pigasus_fifo_opt and extract dropping numbers from json file

import os
import json
import csv

# Multiprocessing
from multiprocessing import Pool

# Write fifo_sizes.csv
def write_fifo_sizes(trace, fifo_sizes):
    with open('fifo_sizes_' + trace + '.csv', 'w') as f:
        writer = csv.writer(f)
        for size in fifo_sizes:
            writer.writerow([size])

# Run build/pigasus_fifo_opt
def run_pigasus_fifo_opt(trace, num_stages):
    # Redirect output and stderr to /dev/null
    os.system('build/pigasus_fifo_opt traces/' + trace + '.csv ' + str(num_stages) + ' fifo_sizes_' + trace + '.csv > /dev/null 2>&1')

# Extract dropping numbers from json file
def extract_dropping_numbers(trace):
    with open('outputs/pigasus_fifo_opt/' + trace + '/stats.json') as f:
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

# Main function
def optimize(trace):
    # Open file for stdout
    f = open(trace + '.out', 'w')

    MIN_SIZES = [64, 2, 2, 2, 2, 2, 2, 2, 2, 4, 128, 4, 64]
    SIM_NUM_MODULES = [2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 5, 6, 6]
    THRESHOLD = 2 # In percentage

    # Create fifo_sizes as 13 length list of -1
    fifo_sizes = [-1] * 13

    for i in range(len(fifo_sizes)):
        # Star with MIN_SIZE and double till no packet drop
        fifo_sizes[i] = MIN_SIZES[i]
        while True:
            write_fifo_sizes(trace, fifo_sizes)
            run_pigasus_fifo_opt(trace, SIM_NUM_MODULES[i])
            drop_rate = extract_dropping_numbers(trace)
            print(fifo_sizes, drop_rate, file=f)
            f.flush()
            if drop_rate == 0:
                break
            fifo_sizes[i] *= 2
        # Once range is found, halve the size till drop starts and update range
        lower = max(MIN_SIZES[i], fifo_sizes[i] // 2)
        upper = fifo_sizes[i]

        while ((upper - lower) / lower * 100) > THRESHOLD:
            fifo_sizes[i] = (lower + upper) // 2
            write_fifo_sizes(trace, fifo_sizes)
            run_pigasus_fifo_opt(trace, SIM_NUM_MODULES[i])
            drop_rate = extract_dropping_numbers(trace)
            print(fifo_sizes, drop_rate, file=f)
            f.flush()
            if drop_rate == 0:
                upper = fifo_sizes[i]
            else:
                lower = fifo_sizes[i] + 1

        fifo_sizes[i] = upper


# Example
fifo_sizes = [-1,
             -1, -1, -1, -1, -1, -1, -1, -1,
             -1,
             -1,
             -1,
             -1]
traces = ['mixed-1', 'mixed-2', 'mixed-3', 'mixed-4', 'mixed-5', 'normal-7', 'normal-12']
trace = 'mixed-3'

# Use multiprocessing to run optimize for each trace

def run_optimize(trace):
    optimize(trace)

pool = Pool(processes = 7)
pool.map(run_optimize, traces)
pool.close()

# write_fifo_sizes(trace, fifo_sizes)
# run_pigasus_fifo_opt(trace, 6)
# drop_rate = extract_dropping_numbers(trace)
# print(fifo_sizes, drop_rate)

# print(optimize(trace,acceptable_values))
