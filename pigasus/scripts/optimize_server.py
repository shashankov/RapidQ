# Write mod_sizes.csv, run build/pigasus_server_opt and extract dropping numbers from json file

import os
import json
import csv

# Multiprocessing
from multiprocessing import Pool

# Write mod_sizes.csv
def write_mod_sizes(trace, mod_sizes):
    with open('mod_sizes_' + trace + '.csv', 'w') as f:
        writer = csv.writer(f)
        for size in mod_sizes:
            writer.writerow([size])

# Run build/pigasus_server_opt
def run_pigasus_server_opt(trace, num_stages):
    # Redirect output and stderr to /dev/null
    os.system('build/pigasus_server_opt traces/' + trace + '.csv ' + str(num_stages) + ' mod_sizes_' + trace + '.csv > /dev/null 2>&1')

# Extract dropping numbers from json file
def extract_dropping_numbers(trace):
    with open('outputs/pigasus_server_opt/' + trace + '/stats.json') as f:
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
def optimize(trace, acceptable_values):
    # Open file for stdout
    f = open(trace + '.out', 'w')

    # Create mod_sizes
    mod_sizes = []

    # Start with largest values
    for i in range(len(acceptable_values)):
        # If list of lists loop over each sub list
        if isinstance(acceptable_values[i][0], list):
            for j in range(len(acceptable_values[i])):
                # Sort descending order
                acceptable_values[i][j].sort(reverse=True)
                mod_sizes.append(acceptable_values[i][j][0])
        else:
            acceptable_values[i].sort(reverse=True)
            mod_sizes.append(acceptable_values[i][0])

    # Make each value smaller until it starts dropping packets
    mod_index = 0
    for i in range(len(acceptable_values)):
        if isinstance(acceptable_values[i][0], list):
            for j in range(len(acceptable_values[i])):
                for value in acceptable_values[i][j]:
                    mod_sizes[mod_index] = value
                    write_mod_sizes(trace, mod_sizes)
                    run_pigasus_server_opt(trace, i + 2)
                    drop_rate = extract_dropping_numbers(trace)

                    # Print to file and flush
                    print(mod_sizes, drop_rate, file=f)
                    f.flush()

                    if drop_rate > 0:
                        mod_sizes[mod_index] = acceptable_values[i][j][acceptable_values[i][j].index(value) - 1]
                        break
                print ('Chose value:', mod_sizes[mod_index], 'for module', i, 'sub module', j, file=f)
                f.flush()
                mod_index += 1
        else:
            for value in acceptable_values[i]:
                mod_sizes[mod_index] = value
                write_mod_sizes(trace, mod_sizes)
                run_pigasus_server_opt(trace, i + 2)
                drop_rate = extract_dropping_numbers(trace)
                print(mod_sizes, drop_rate, file=f)
                f.flush()

                if drop_rate > 0:
                    mod_sizes[mod_index] = acceptable_values[i][acceptable_values[i].index(value) - 1]
                    break
            print ('Chose value:', mod_sizes[mod_index], 'for module', i, file=f)
            f.flush()
            mod_index += 1


# Acceptable values for mod_sizes
acceptable_values = [[0.5, 1, 2],
                     [[0.5, 1, 2],
                     [0.5, 1, 2],
                     [0.5, 1, 2],
                     [0.5, 1, 2],
                     [0.5, 1, 2],
                     [0.5, 1, 2],
                     [0.5, 1, 2],
                     [0.5, 1, 2]],
                     [0.25, 0.5, 1, 2],
                     [0.5, 1, 2, 4],
                     [0.5, 1, 2]]
# Example
mod_sizes = [1,
             1, 1, 1, 1, 1, 1, 1, 1,
             1,
             1,
             1]
traces = ['mixed-1', 'mixed-2', 'mixed-3', 'mixed-4', 'mixed-5', 'normal-7', 'normal-12']
trace = 'normal-12'

# Use multiprocessing to run optimize for each trace

def run_optimize(trace):
    optimize(trace, acceptable_values)

pool = Pool(processes=7)
pool.map(run_optimize, traces)
pool.close()

# write_mod_sizes(trace, mod_sizes)
# run_pigasus_server_opt(trace, 6)
# drop_rate = extract_dropping_numbers(trace)
# print(mod_sizes, drop_rate)

# print(optimize(trace,acceptable_values))
