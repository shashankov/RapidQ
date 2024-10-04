#!/usr/bin/python3
# Read json file in outputs/mvm_out/stats.json and calculate aggregated bandwidth

import json
import sys

stats_file = sys.argv[1]
f = open(stats_file, 'r')
stats = json.load(f)

aggr_bandwidth = 0
data = []
for module in stats['modules']:
    if ('delay_element' in module['name']) and ('top.noc.router' in module['name']):
        if 'delay_element_0' in module['name']:
            continue
        for counter in module['counters']:
            if counter['name'] == 'throughput':
                for stat in counter['stats']:
                    if stat['type'] == 'throughput':
                        aggr_bandwidth += stat['value']
                        data.append([module['name'], stat['value']])

# Sort data based on module name
data.sort(key=lambda x: x[0])

# Print data with new line
# for d in data:
#     print(d[0], d[1])

print(aggr_bandwidth)
