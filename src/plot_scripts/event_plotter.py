#!/usr/bin/python3

#!/usr/bin/python3

import matplotlib.pyplot as plt
import pandas as pd
import numpy as np
import sys
import os

if __name__ == "__main__":
    sys.argv.pop(0)

    show = False
    if (sys.argv[-1] == "show"):
        show = True
        sys.argv.pop(-1)

    ofile_name = sys.argv[0]
    sys.argv.pop(0)

    if (len(sys.argv) % 2 != 0):
        print("Incorrect Usage")
        exit(-1)

    fig, ax = plt.subplots(nrows=len(sys.argv)//2, sharex=True, gridspec_kw={'hspace': 0}, squeeze=False)
    colors = plt.rcParams["axes.prop_cycle"]()

    manager = plt.get_current_fig_manager()
    # manager.full_screen_toggle()

    ax[-1][0].set_xlabel("Time (s)")

    for i in range(0, len(sys.argv), 2):
        row = i // 2
        c = next(colors)["color"]

        try:
            pd_df = pd.read_csv(sys.argv[i], sep=',', header=None)
        except pd.errors.EmptyDataError:
            pd_df = pd.DataFrame({0: [], 1: []})
       #  pd_df.sort_values(by=[0], inplace=True, kind='mergesort')

        ax[row][0].set(ylim=(0, 2), yticks=np.arange(1, 2))
        ax[row][0].set_yticklabels([sys.argv[i + 1]])

        ax[row][0].eventplot(pd_df[1], orientation="horizontal", lineoffsets=[1], linewidth=0.75)

    fig.tight_layout()
    plt.savefig(ofile_name)

    if (show):
        plt.show()