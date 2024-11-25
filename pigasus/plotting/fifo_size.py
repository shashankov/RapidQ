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
    # os.system('./build/pigasus_fifo traces/' + trace + '.csv')

    filename = output_dir + '/' + trace + '/stats.json'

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
                            max_sizes[module['name']] = stat['value']
                            # if 'flit' in module['name']:
                            #     max_sizes[module['name']] = stat['value'] * 64

    return max_sizes

# Run the traces in parallel
pool = multiprocessing.Pool()
max_sizes = pool.map(run_trace, traces)

# Restructure the data to take fifo name as key with max size as list
fifo_sizes = {}
for trace in max_sizes:
    for fifo, size in trace.items():
        if fifo not in fifo_sizes:
            fifo_sizes[fifo] = []
        fifo_sizes[fifo].append(size)

# Sort the data by fifo name
fifo_sizes = dict(sorted(fifo_sizes.items()))
print(fifo_sizes)

# Plo only len fifo data
x = np.arange(len(traces))*12  # the label locations
width = 0.5  # the width of the bars
multiplier = 0

fig, ax = plt.subplots(layout='constrained', figsize=(20, 5))
# Set y axis to be log scale
ax.set_yscale('log')

for attribute, measurement in fifo_sizes.items():
    # if ('widelen' in attribute):
    #     continue
    # else:
    offset = width * multiplier
    rects = ax.bar(x + offset, measurement, width, label=attribute)
    ax.bar_label(rects, padding=3)
    multiplier += 1

# Get keys with len in them
fifo_names = [key for key in fifo_sizes.keys() if 'len' in key]

# Add some text for labels, title and custom x-axis tick labels, etc.
ax.set_ylabel('Max occupancy')
ax.set_title('Max FIFO occupancy by trace')
ax.set_xticks(x + (len(fifo_names) - 1) * width / 2, traces)
ax.legend()

plt.savefig(output_dir + '/fifo_size.png', dpi=300)
