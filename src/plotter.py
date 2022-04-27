#!/usr/bin/python3

import matplotlib.pyplot as plt
import pandas as pd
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

    if (len(sys.argv) % 3 != 0):
        print("Incorrect Usage")
        exit(-1)

    yaxis1_name = ""
    yaxis2_name = ""

    title = ["Plot of "]

    fig, ax1 = plt.subplots()
    colors = plt.rcParams["axes.prop_cycle"]()

    manager = plt.get_current_fig_manager()
    manager.full_screen_toggle()

    ax1.set_xlabel("Time (s)")
    ax2 = ""

    for i in range(0, len(sys.argv), 3):
        c = next(colors)["color"]

        pd_df = pd.read_csv(sys.argv[i], sep=' ', header=None)
        pd_df.sort_values(by=[0], inplace=True, kind='mergesort')

        if (yaxis1_name):
            if (yaxis1_name != sys.argv[i + 1]):
                if (yaxis2_name):
                    if (yaxis2_name != sys.argv[i + 1]):
                        print("Incorrect Usage")
                        exit(-1)
                    else:
                        ax2.plot(pd_df[0], pd_df[1], label=sys.argv[i + 2], color = c)
                else:
                    yaxis2_name = sys.argv[i + 1].title()
                    ax2 = ax1.twinx()
                    ax2.set_ylabel(yaxis2_name)
                    ax2.plot(pd_df[0], pd_df[1], label=sys.argv[i + 2], color = c)
            else:
                ax1.plot(pd_df[0], pd_df[1], label=sys.argv[i + 2], color = c)
        else:
            yaxis1_name = sys.argv[i + 1].title()
            ax1.set_ylabel(yaxis1_name)
            ax1.plot(pd_df[0], pd_df[1], label=sys.argv[i + 2], color = c)

        if (i == len(sys.argv) - 3) and (i != 0):
            title.append("and ")
        title.append((sys.argv[i + 2] + "'s " + sys.argv[i + 1]).lower())
        if (i != len(sys.argv) - 3):
            title.append(", ")

    title.append(" with time")

    ax1.legend(loc = "upper left")
    if (ax2):
        ax2.legend(loc = "upper right")

    plt.title(''.join(title), y=1.08)
    fig.tight_layout()
    plt.savefig(ofile_name)

    if (show):
        plt.show()
