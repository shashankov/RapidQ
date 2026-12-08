# Read json and find entries

import json
import os
import sys

dir = "./outputs/rapidd_opt/"

traces = ["trace", "trace_050", "trace_100", "trace_150", "trace_200", "trace_250"]

# Run all traces
for trace in traces:
    os.system(f"build/rapidd_pt0 traces/overload/{trace}.csv 5 mod_sizes.csv 1E-6")

# Find all directories in the given directory
def find_dirs(path):
    dirs = []
    for root, subdirs, files in os.walk(path):
        for subdir in subdirs:
            dirs.append(os.path.join(root, subdir))
    return dirs

trace_dirs = find_dirs(dir)

for trace_dir in trace_dirs:
    print (f"Processing directory: {trace_dir}")
    # Read stats.json file
    stats_file = os.path.join(trace_dir, "stats.json")
    if not os.path.exists(stats_file):
        print(f"File {stats_file} does not exist")
        continue
    with open(stats_file, "r") as f:
        data = json.load(f)

    occupancy = {}
    # Find modules with "fifo" in their name
    for module in data["modules"]:
        if "fifo" in module["name"]:
            # Search for counter with name "max_occupancy"
            for counter in module["counters"]:
                if counter["name"] == "max_occupancy":
                    # Find stat of type max
                    for stat in counter["stats"]:
                        if stat["type"] == "max":
                            occupancy[module["name"]] = stat["value"]
                            break

    # Print occupancy sorted by key
    for key in sorted(occupancy.keys()):
        print(f"{key}: {occupancy[key]}")
    print("\n")
