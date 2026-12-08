import pandas as pd
import matplotlib.pyplot as plt

percentiles = ['50', '80', '90', '95', '98', '99', '100']
latencies = ['1', '10']
traces = ['mixed-1', 'mixed-2', 'mixed-3', 'mixed-4', 'mixed-5', 'normal-7', 'normal-12']
scriptname = 'optimize_server_pt0.1_onestage'
prefix = 'outputs_old/' + scriptname
isflit = True

# Make dictionary with trace as key
data = {}
for trace in traces:
    data[trace] = {}
    for latency in latencies:
        data[trace][latency] = {}
        for percentile in percentiles:
            data[trace][latency][percentile] = 0

# Read data from files
for percentile in percentiles:
    for latency in latencies:
        file_name = prefix + '_' + latency + 'u_' + percentile + '/results_' + scriptname + '.csv'
        df = pd.read_csv(file_name, header=None)
        for trace in traces:
            if isflit:
                data[trace][latency][percentile] = (df.loc[df[0] == trace].values[0][11]) * 50
            else:
                data[trace][latency][percentile] = (df.loc[df[0] == trace].values[0][12]) * 2

# Subtrace starting from 50 to convert into differences
for trace in traces:
    for latency in latencies:
        current_sum = 0
        for i in range(0, len(percentiles)):
            data[trace][latency][percentiles[i]] -= current_sum
            current_sum += data[trace][latency][percentiles[i]]

# Plot data grouped by trace and then by latency as a stacked bar chart of percentiles
plt.figure(figsize=(10, 5))

# Choose colors as shades of orange with percentage
alphas = {50: 1, 80: 0.8, 90: 0.65, 95: 0.45, 98: 0.35, 99: 0.25, 100: 0.15}
textcolor = {50: 'white', 80: 'white', 90: 'white', 95: 'black', 98: 'black', 99: 'black', 100: 'black'}

x_offset = 0
for trace in traces:
    prev_vals = [0] * len(latencies)
    for percentile in percentiles:
        vals = []
        for latency in latencies:
            vals.append(data[trace][latency][percentile])
        # Append latencies with trace name

        # Choose x offsets to join bars
        x_offsets = [x * 0.9 + x_offset for x in range(len(latencies))]
        plt.bar(x_offsets, [val / 1 for val in vals], bottom=[val / 1 for val in prev_vals], label=percentile, color='maroon', alpha=alphas[int(percentile)])

        prev_vals = [sum(x) for x in zip(prev_vals, vals)]

        # If vals are nonzero add a text label with percentile
        for i in range(len(latencies)):
            if vals[i] != 0:
                if isflit:
                    plt.text(x_offsets[i] - (0.36 if percentile == '100' else 0.28), prev_vals[i]/1 - 3.5/1, percentile + '%', fontsize=8, color=textcolor[int(percentile)])
                else:
                    plt.text(x_offsets[i] - (0.43 if percentile == '100' else 0.32), prev_vals[i]/1 - 0.04/1, percentile + '%', fontsize=8, color=textcolor[int(percentile)])


    x_offset += 0.9 * len(latencies) + 0.5

# latency_labels = ['0.1u', '1u', '10u', '0.1m', '1m']
latency_labels = ['1 $\mu$s', '10 $\mu$s']
latencies_trace = [x for x in latency_labels for y in traces]
xlabels = [0.9 * x + (0.9 * len(latencies) + 0.5) * y for x in range(len(latencies)) for y in range(len(traces))]
xlabels += [(0.9 * (len(latencies) - 1) / 2 + (0.9 * len(latencies) + 0.5) * y) + 0.001 for y in range(len(traces))]
latencies_trace += traces

# Change xticks to latencies with trace name
plt.xticks(xlabels, latencies_trace, fontsize=13)

# Set vertical alignment with offset for the trace labels to be below the others
for t in plt.gca().get_xticklabels():
    if t.get_text() in traces:
        t.set_y(-0.18)
    else:
        # Rotate label
        t.set_rotation(45)
        t.set_horizontalalignment('right')

if isflit:
    plt.ylabel('CPM Throughput (Gbps)', fontsize=14)
else:
    plt.ylabel('NFPM Rules Throughput (rules/cycle)', fontsize=14)
# Recreate legend with percentages
# plt.legend(labels=[x + '%' for x in percentiles], bbox_to_anchor=(0., 1.02, 1., .102), loc='lower left',
#                       ncols=7, mode="expand", borderaxespad=0., fontsize=11)
# ax.legend(bbox_to_anchor=(0., 1.02, 1., .102), loc='lower left',
#                       ncols=4, mode="expand", borderaxespad=0., fontsize=11)
# Set legend title font size
# plt.gca().get_legend().get_title().set_fontsize('11')

# Increase font size
plt.xticks(fontsize=13)
plt.yticks(fontsize=12)

# Set ylimit to 2.5
if isflit:
    plt.ylim(0, 100)
else:
    plt.ylim(0, 2)

# Create y grid and put it behind the bars
plt.grid(axis='y')
plt.gca().set_axisbelow(True)

# Add minor ticks for y axis
plt.minorticks_on()
plt.tick_params(axis='x', which='minor', bottom=False)

# Also make minor grid lines for y axis and put it behind the bars
plt.grid(axis='y', which='minor', linestyle='--', alpha=0.4)
plt.gca().set_axisbelow(True)

# Relayout the plot
plt.tight_layout()

if isflit:
    plt.savefig(prefix + '_flits_new.svg')
else:
    plt.savefig(prefix + '_rules.png', dpi = 600)
plt.close()
