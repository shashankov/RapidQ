# Write mod_sizes.csv, run build/pigasus_server_opt and extract dropping numbers from json file

import os
import json
import csv
import math

# Multiprocessing
from multiprocessing import Pool

THRESHOLD = 10E-6 # In seconds
OUTPUT_DIR = 'outputs/optimize_rapidd_pt0.1_rules_' + str(int(THRESHOLD * 1E6)) + 'u'
OLD_OUTPUT_DIR = 'outputs/optimize_rapidd_pt0.1_' + str(int(0.1E-6 * 1E6)) + 'u_' + str(100) + '/'
PERCENTILE = 100
MAX_SIZES = [[2] * 14] * 30
memoized = [{}] * 30

# Write mod_sizes.csv
def write_mod_sizes(trace, mod_sizes):
    with open(OUTPUT_DIR + 'mod_sizes_' + trace + '.csv', 'w') as f:
        writer = csv.writer(f)
        for size in mod_sizes:
            writer.writerow([size])

# Run build/pigasus_server_opt
def run_pigasus_server_opt(trace, num_stages):
    # Redirect output and stderr to /dev/null
    os.system('build/rapidd_pt0 traces/rapidd/' + trace + '.csv ' + str(num_stages) + ' ' + OUTPUT_DIR + 'mod_sizes_' + trace + '.csv ' + str(THRESHOLD) + ' > /dev/null 2>&1')


# Extract dropping numbers from json file
def extract_dropping_numbers(trace):
    with open('outputs/rapidd_opt/' + trace + "_" + str(int(THRESHOLD * 1E6)) + '/stats.json') as f:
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
    with open('outputs/rapidd_opt/' + trace + "_" + str(int(THRESHOLD * 1E6)) + '/stats.json') as f:
        data = json.load(f)
        modules = data['modules']

        max_percentile = 0

        total_rules_flits = 0
        total_flits = 0
        for module in modules:
            if '.fpm_downshift_fifo' in module['name']:
                for counter in module['counters']:
                    if counter['name'] == 'flit_count':
                        for stat in counter['stats']:
                            if stat['type'] == 'sum':
                                if stat['modifier'] == 'none':
                                    total_rules_flits = stat['value']
            elif '.fpm_flit_fifo' in module['name']:
                for counter in module['counters']:
                    if counter['name'] == 'flit_count':
                        for stat in counter['stats']:
                            if stat['type'] == 'sum':
                                if stat['modifier'] == 'none':
                                    total_flits = stat['value']
        # print ('Trace:', trace, 'Total flits:', total_flits)

        # Find module with fifo in the name
        for module in modules:
            if 'fifo' in module['name']:
                # In counters find the one with name latency
                gt_flits = 0
                for counter in module['counters']:
                    if counter['name'] == 'flit_count':
                        # Find stats of name max
                        for stat in counter['stats']:
                            if stat['type'] == 'sum':
                                if stat['modifier'] == 'greater than':
                                    gt_flits = stat['value']
                if 'flit' in module['name']:
                    if (total_flits > 0) and ((gt_flits / total_flits) > max_percentile):
                        max_percentile = gt_flits / total_flits
                else:
                    if (total_rules_flits > 0) and ((gt_flits / total_rules_flits) > max_percentile):
                        max_percentile = gt_flits / total_rules_flits

        return 100 * (1 - max_percentile)

# Main function
def optimize(trace_index):
    trace = traces[trace_index]

    SIM_NUM_MODULES = [6] * 14

    # Get current script name and remove .py
    script_name = os.path.basename(__file__)
    script_name = script_name[:script_name.index('.py')]

    # Open file for stdout
    f = open(OUTPUT_DIR + script_name + "_" + trace + "_" + str(int(THRESHOLD * 1E6)) + '.out', 'w')

    # Set mod_sizes to MAX_SIZES beyond the STAGE for others use old values
    mod_sizes = MAX_SIZES[trace_index]

    for i in range(len(mod_sizes)):
        mod_sizes[i] = MAX_SIZES[trace_index][i]
        lower = 0.1
        upper = 0.1
        while True:
            if tuple(mod_sizes) in memoized[trace_index]:
                (min_percentile, drop_rate) = memoized[trace_index][tuple(mod_sizes)]
                print('[Memoized]', file=f)
            else:
                write_mod_sizes(trace, mod_sizes)
                run_pigasus_server_opt(trace, SIM_NUM_MODULES[i])
                min_percentile = extract_max_fifo_latency(trace)
                drop_rate = extract_dropping_numbers(trace)
                memoized[trace_index][tuple(mod_sizes)] = (min_percentile, drop_rate)

            print(mod_sizes, min_percentile, drop_rate, file=f)
            f.flush()
            if min_percentile < PERCENTILE or drop_rate > 0:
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
            write_mod_sizes(trace, mod_sizes)
            run_pigasus_server_opt(trace, SIM_NUM_MODULES[i])
            min_percentile = extract_max_fifo_latency(trace)
            drop_rate = extract_dropping_numbers(trace)
            print(mod_sizes, min_percentile, drop_rate, upper, lower, file=f)
            f.flush()
            if min_percentile < PERCENTILE or drop_rate > 0:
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

# Example
mod_sizes = [1,
             1, 1, 1, 1, 1, 1, 1, 1,
             1,
             1,
             1]
traces = ['E5_cadets-deduplicated_part205',
          'E5_cadets-deduplicated_part276',
          'E5_cadets-deduplicated_part439',
          'E5_cadets-deduplicated_part531',
          'E5_cadets-deduplicated_part599',
          'E5_cadets-deduplicated_part731',
          'E5_cadets-deduplicated_part744',
          'E5_cadets-deduplicated_part1031',
          'E5_cadets-deduplicated_part1613',
          'E5_cadets-deduplicated_part1766',
          'E5_cadets-deduplicated_part1062.100k',
          'E5_cadets-deduplicated_part1242.100k',
          'E5_cadets-deduplicated_part1287.100k',
          'E5_cadets-deduplicated_part1297.100k',
          'E5_cadets-deduplicated_part1316.100k',
          'E5_cadets-deduplicated_part1326.100k',
          'E5_cadets-deduplicated_part1348.100k',
          'E5_cadets-deduplicated_part1442.100k',
          'E5_cadets-deduplicated_part1444.100k',
          'E5_cadets-deduplicated_part1459.100k',
          'E5_cadets-deduplicated_part1530.100k',
          'E5_cadets-deduplicated_part1674.100k',
          'E5_cadets-deduplicated_part168.100k',
          'E5_cadets-deduplicated_part1789.100k',
          'E5_cadets-deduplicated_part1873.100k',
          'E5_cadets-deduplicated_part1883.100k',
          'E5_cadets-deduplicated_part200.100k',
          'E5_cadets-deduplicated_part445.100k',
          'E5_cadets-deduplicated_part578.100k',
          'E5_cadets-deduplicated_part585.100k']

# Get current script name and remove .py
script_name = os.path.basename(__file__)
script_name = script_name[:script_name.index('.py')]

percentiles = [100, 99, 98, 95, 90, 80, 50]

for percentile in percentiles:
    PERCENTILE = percentile
    OUTPUT_DIR = 'outputs/optimize_rapidd_pt0.1_rules_' + str(int(THRESHOLD * 1E6)) + 'u_' + str(percentile) + '/'
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    pool = Pool(processes=30)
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
