# Read input and small_tri traces and create a mixed trace
import random
import sys

# Read percentage from command line argument
percentage = float(sys.argv[1])
times = int(sys.argv[2])

with open('traces/3d_rendering/input_trace_faas_trace.csv', 'r') as f:
    input_trace = f.readlines()

with open('traces/3d_rendering/small_tri_trace_faas_trace.csv', 'r') as f:
    small_tri_trace = f.readlines()

mixed_trace = [input_trace[0]]
input_trace = input_trace[1:]
small_tri_trace = small_tri_trace[1:]

# Create a mix by removing percentage% of the input trace lines from the front
start_index = int(len(input_trace) * percentage / 100)

# Calculate how much of bulk was removed by reading the first column
def get_bulk(trace_lines):
    bulk = 0
    for line in trace_lines:
        parts = line.strip().split(',')
        if len(parts) > 0:
            bulk += int(parts[0])
    return bulk

removed_bulk = get_bulk(input_trace[:start_index]) / times

# Now create the mixed trace
mixed_trace += input_trace[start_index:]
len_before = len(mixed_trace)

# Randomly select lines from small_tri_trace until we reach removed_bulk
for i in range(times):
    current_bulk = 0
    burst = []
    while current_bulk < removed_bulk:
        line = small_tri_trace[random.randint(0, len(small_tri_trace) - 1)]
        parts = line.strip().split(',')
        if len(parts) > 0:
            line_bulk = int(parts[0])
            burst.append(line)
            current_bulk += line_bulk
        print(f"Current bulk: {current_bulk}/{removed_bulk}", end='\r')
    # Add burst uniformly into mixed_trace
    insert_index = len_before // (times + 1) * (times - i)
    print(f"\ninsert_index: {insert_index}")
    mixed_trace = mixed_trace[:insert_index] + burst + mixed_trace[insert_index:]

# Round percentage to avoid issues with filenames
percentage_str = str(round(percentage, 1)).replace('.', '_')
with open(f'traces/3d_rendering/mixed_{percentage_str}_{times}.csv', 'w') as f:
    f.writelines(mixed_trace)
