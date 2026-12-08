# Write mod_sizes.csv, run build/pigasus_server_opt and extract dropping numbers from json file

import os
import json
import csv
import math

# Multiprocessing
from multiprocessing import Pool

OUTPUT_DIR = 'outputs/optimize_server_pt0_100u/'
THRESHOLD = 100E-6 # In seconds

# Write mod_sizes.csv
def write_mod_sizes(trace, mod_sizes):
    with open(OUTPUT_DIR + 'mod_sizes_' + trace + '.csv', 'w') as f:
        writer = csv.writer(f)
        for size in mod_sizes:
            writer.writerow([size])

# Run build/pigasus_server_opt
def run_pigasus_server_opt(trace, num_stages):
    # Redirect output and stderr to /dev/null
    os.system('build/pigasus_server_opt_pt0 traces/' + trace + '.csv ' + str(num_stages) + ' ' + OUTPUT_DIR + 'mod_sizes_' + trace + '.csv ' + str(THRESHOLD) + ' > /dev/null 2>&1')


# Extract dropping numbers from json file
def extract_dropping_numbers(trace):
    with open('outputs/pigasus_server_opt/' + trace + '_' + str(int(THRESHOLD * 1E6)) + '/stats.json') as f:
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

# Extract latency numbers from json file
def extract_max_fifo_latency(trace):
    with open('outputs/pigasus_server_opt/' + trace + '_' + str(int(THRESHOLD * 1E6)) + '/stats.json') as f:
        data = json.load(f)
        modules = data['modules']

        max_latency = 0

        # Find module with fifo in the name
        for module in modules:
            if 'fifo' in module['name']:
                # In counters find the one with name latency
                for counter in module['counters']:
                    if counter['name'] == 'latency':
                        # Find stats of name max
                        for stat in counter['stats']:
                            if stat['type'] == 'max':
                                if stat['value'] > max_latency:
                                    max_latency = stat['value']
                                # return stat['value']

        return max_latency

# Main function
def optimize(trace):
    MAX_SIZES = [2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 2]
    SIM_NUM_MODULES = [2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 5, 6]

    # Get current script name and remove .py
    script_name = os.path.basename(__file__)
    script_name = script_name[:script_name.index('.py')]

    # Open file for stdout
    f = open(OUTPUT_DIR + script_name + "_" + trace + '.out', 'w')

    # Create mod_sizes
    mod_sizes = [4] * 12

    for i in range(len(mod_sizes)):
        mod_sizes[i] = MAX_SIZES[i]
        lower = 0.1
        upper = 0.1
        while True:
            write_mod_sizes(trace, mod_sizes)
            run_pigasus_server_opt(trace, SIM_NUM_MODULES[i])
            max_latency = extract_max_fifo_latency(trace)
            drop_rate = extract_dropping_numbers(trace)
            print(mod_sizes, max_latency, drop_rate, file=f)
            f.flush()
            if max_latency > (THRESHOLD * 400E6) or drop_rate > 0:
                lower = mod_sizes[i]
                upper = mod_sizes[i] * 2
                break
            if mod_sizes[i] == 0.1:
                lower = upper = 0.1
                break
            mod_sizes[i] = max(0.1, mod_sizes[i] / 2)

        while (upper - lower) > 0.10001:
            # Round to 1 decimal place
            mod_sizes[i] = round((lower + upper) / 2, 1)
            write_mod_sizes(trace, mod_sizes)
            run_pigasus_server_opt(trace, SIM_NUM_MODULES[i])
            max_latency = extract_max_fifo_latency(trace)
            drop_rate = extract_dropping_numbers(trace)
            print(mod_sizes, max_latency, drop_rate, upper, lower, file=f)
            f.flush()
            if max_latency > (THRESHOLD * 400E6) or drop_rate > 0:
                lower = mod_sizes[i]
            else:
                upper = mod_sizes[i]

        mod_sizes[i] = upper


    # Start with largest values
    # for i in range(len(acceptable_values)):
    #     # If list of lists loop over each sub list
    #     if isinstance(acceptable_values[i][0], list):
    #         for j in range(len(acceptable_values[i])):
    #             # Sort descending order
    #             acceptable_values[i][j].sort(reverse=True)
    #             mod_sizes.append(acceptable_values[i][j][0])
    #     else:
    #         acceptable_values[i].sort(reverse=True)
    #         mod_sizes.append(acceptable_values[i][0])

    # write_mod_sizes(trace, mod_sizes)
    # run_pigasus_server_opt(trace, 0 + 2)
    # max_latency = extract_max_fifo_latency(trace)
    # drop_rate = extract_dropping_numbers(trace)

    # # Print to file and flush
    # print(mod_sizes, max_latency, drop_rate, file=f)
    # f.flush()

    # # Make each value smaller until it starts dropping packets
    # mod_index = 0
    # for i in range(len(acceptable_values)):
    #     if isinstance(acceptable_values[i][0], list):
    #         for j in range(len(acceptable_values[i])):
    #             for value in acceptable_values[i][j][1:]:
    #                 mod_sizes[mod_index] = value
    #                 write_mod_sizes(trace, mod_sizes)
    #                 run_pigasus_server_opt(trace, i + 2)
    #                 max_latency = extract_max_fifo_latency(trace)
    #                 drop_rate = extract_dropping_numbers(trace)

    #                 # Print to file and flush
    #                 print(mod_sizes, max_latency, drop_rate, file=f)
    #                 f.flush()

    #                 if max_latency > (THRESHOLD * 400E6) or drop_rate > 0:
    #                     mod_sizes[mod_index] = acceptable_values[i][j][acceptable_values[i][j].index(value) - 1]
    #                     break
    #             print ('Chose value:', mod_sizes[mod_index], 'for module', i, 'sub module', j, file=f)
    #             f.flush()
    #             mod_index += 1
    #     else:
    #         for value in acceptable_values[i][1:]:
    #             mod_sizes[mod_index] = value
    #             write_mod_sizes(trace, mod_sizes)
    #             run_pigasus_server_opt(trace, i + 2)
    #             max_latency = extract_max_fifo_latency(trace)
    #             drop_rate = extract_dropping_numbers(trace)
    #             print(mod_sizes, max_latency, drop_rate, file=f)
    #             f.flush()

    #             if max_latency > (THRESHOLD * 400E6) or drop_rate > 0:
    #                 mod_sizes[mod_index] = acceptable_values[i][acceptable_values[i].index(value) - 1]
    #                 break
    #         print ('Chose value:', mod_sizes[mod_index], 'for module', i, file=f)
    #         f.flush()
    #         mod_index += 1

    return mod_sizes

# Make sure the output directory exists
os.makedirs(OUTPUT_DIR, exist_ok=True)

# Example
mod_sizes = [1,
             1, 1, 1, 1, 1, 1, 1, 1,
             1,
             1,
             1]
traces = ['mixed-1', 'mixed-2', 'mixed-3', 'mixed-4', 'mixed-5', 'normal-7', 'normal-12']
trace = 'normal-12'

pool = Pool(processes=7)

# Run optimize for each trace and store results
results = pool.map(optimize, traces)
pool.close()

# Get current script name and remove .py
script_name = os.path.basename(__file__)
script_name = script_name[:script_name.index('.py')]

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
