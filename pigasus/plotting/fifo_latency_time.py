# Read json file and plot the max fifo occupancy using command line argument

import json
import matplotlib.pyplot as plt
import numpy as np
import sys
import os

# Use multiprocessing to run the traces in parallel
import multiprocessing

output_dir = sys.argv[1]

traces = ['mixed-1', 'mixed-2', 'mixed-3', 'mixed-4', 'mixed-5', 'normal-7', 'normal-12']

def run_trace(trace):
    max_latency = {}

    # Clear the output directory
    # os.system('rm -rf ' + output_dir + '/' + trace)

    # Run the trace
    # os.system('./build/pigasus_server_opt_pt0 traces/' + trace + '.csv 6 outputs/optimize_server_pt0_10u/mod_sizes_' + trace + '.csv')

    i = 0
    while True:
        filename = output_dir + '/' + trace + '/stats_' + str(i) + '.json'
        i += 1

        if not os.path.exists(filename):
            break

        # Read json file
        with open(filename) as f:
            data = json.load(f)

        # Extract modules from json file
        modules = data['modules']

        # Search of entry with name containing 'fifo' but not 'wide'
        for module in modules:
            if 'fifo' in module['name'] and 'wide' not in module['name']:
                counters = module['counters']

                # Find counter for max_occupancy
                for counter in counters:
                    if 'latency' in counter['name'] or 'flit_count' in counter['name']:
                        stats = counter['stats']

                        # Find stat for max
                        for stat in stats:
                            if 'max' in stat['type']:
                                if module['name'] not in max_latency:
                                    max_latency[module['name']] = []
                                max_latency[module['name']].append(stat['value'] / 400E6)
                                # if 'flit' in module['name']:
                                #     max_latency[module['name']] = stat['value'] * 64

    return max_latency

# Run the traces in parallel
pool = multiprocessing.Pool()
max_latency = pool.map(run_trace, traces)

# For each trace and each FIFO, plot the max occupancy with time
i = 0
for trace in max_latency:
    plt.figure(figsize=(10, 5))
    for fifo, sizes in trace.items():
        if 'nfpm_flit_fifo' in fifo:
            plt.plot(sizes, label=fifo)

    # Also draw a flat line at y = 10E-6
    plt.axhline(y=10E-6, color='r', linestyle='--', label='10us')

    plt.title('Max FIFO Latency')
    plt.xlabel('Time')
    plt.ylabel('Max Latency')
    plt.tight_layout()
    plt.grid()
    handles, labels = plt.gca().get_legend_handles_labels()
    labels, handles = zip(*sorted(zip(labels, handles), key=lambda t: t[0]))
    plt.legend(handles, labels)
    plt.savefig(output_dir + '/' + traces[i] + '_fifo_100us.png', dpi=600)
    plt.close()

    # Find all keys that contain fpm_len_fifo and plot them together
    plt.figure(figsize=(10, 5))
    for fifo, sizes in trace.items():
        if 'fpm_len_fifo' in fifo:
            plt.plot(sizes, label=fifo)
    # Also draw a flat line at y = 10E-6
    plt.axhline(y=10E-6, color='r', linestyle='--', label='10us')

    plt.title('Max FIFO occupancy for ' + traces[i])
    plt.xlabel('Time')
    plt.ylabel('Max occupancy')
    # Sort the legend
    handles, labels = plt.gca().get_legend_handles_labels()
    labels, handles = zip(*sorted(zip(labels, handles), key=lambda t: t[0]))
    plt.legend(handles, labels)
    # plt.legend()
    plt.tight_layout()
    plt.grid()

    plt.savefig(output_dir + '/' + traces[i] + '_fpm_len_fifo_100us.png', dpi=600)
    plt.close()

    i += 1
