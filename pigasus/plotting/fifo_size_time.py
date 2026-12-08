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
    max_sizes = {}

    # Run the trace
    # os.system('./build/pigasus_flit_fifo traces/' + trace + '.csv')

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

        # Search of entry with name containing 'fifo'
        for module in modules:
            if 'fifo' in module['name']:
                counters = module['counters']

                # Find counter for max_occupancy
                for counter in counters:
                    if 'max_occupancy' in counter['name']:
                        stats = counter['stats']

                        # Find stat for max
                        for stat in stats:
                            if 'max' in stat['type']:
                                if module['name'] not in max_sizes:
                                    max_sizes[module['name']] = []
                                max_sizes[module['name']].append(stat['value'])
                                # if 'flit' in module['name']:
                                #     max_sizes[module['name']] = stat['value'] * 64

    return max_sizes

# Run the traces in parallel
pool = multiprocessing.Pool()
max_sizes = pool.map(run_trace, traces)

# For each trace and each FIFO, plot the max occupancy with time
i = 0
for trace in max_sizes:
    for fifo, sizes in trace.items():
        plt.figure(figsize=(10, 5))
        plt.plot(sizes)
        plt.title('Max FIFO occupancy for ' + fifo)
        plt.xlabel('Time')
        plt.ylabel('Max occupancy')
        plt.tight_layout()
        plt.grid()
        # plt.show()
        plt.savefig(output_dir + '/' + traces[i] + '/' + fifo + '.png')
        plt.close()

    # Find all keys that contain fpm_len_fifo and plot them together
    plt.figure(figsize=(10, 5))
    for fifo, sizes in trace.items():
        if 'fpm_len_fifo' in fifo:
            plt.plot(sizes, label=fifo)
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

    plt.savefig(output_dir + '/' + traces[i] + '/fpm_len_fifo.png')
    plt.close()

    i += 1
