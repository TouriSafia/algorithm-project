
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt


# ==========================================
# 1. READ THE THREE CSV FILES
# ==========================================

highest_profit = pd.read_csv("highest_profit_summary.csv")
lowest_weight = pd.read_csv("lowest_weight_summary.csv")
highest_ratio = pd.read_csv("highest_ratio_summary.csv")


# ==========================================
# 2. CALCULATE AVERAGE PROFIT BY FAMILY
# ==========================================

hp_avg = highest_profit.groupby("family")["total_profit"].mean()
lw_avg = lowest_weight.groupby("family")["total_profit"].mean()
hr_avg = highest_ratio.groupby("family")["total_profit"].mean()


# Keep only families present in all three files

common_families = sorted(
    set(hp_avg.index) &
    set(lw_avg.index) &
    set(hr_avg.index)
)

hp_avg = hp_avg.loc[common_families]
lw_avg = lw_avg.loc[common_families]
hr_avg = hr_avg.loc[common_families]


# ==========================================
# 3. DISPLAY THE RESULTS
# ==========================================

print("\nAVERAGE PROFIT BY FAMILY")
print("-" * 80)

print(
    f"{'Family':<20}"
    f"{'Highest Profit':>18}"
    f"{'Lowest Weight':>18}"
    f"{'Highest Ratio':>18}"
)

print("-" * 80)

for family in common_families:
    print(
        f"{family:<20}"
        f"{hp_avg[family]:>18.2f}"
        f"{lw_avg[family]:>18.2f}"
        f"{hr_avg[family]:>18.2f}"
    )


# ==========================================
# 4. PREPARE THE GROUPED BAR CHART
# ==========================================

x = np.arange(len(common_families))
bar_width = 0.25

# Create two vertically stacked axes
fig, (ax_top, ax_bottom) = plt.subplots(
    2, 1,
    sharex=True,
    figsize=(14, 8),
    gridspec_kw={
        "height_ratios": [3, 1],
        "hspace": 0.06
    }
)


# ==========================================
# 5. DRAW THE BARS ON BOTH AXES
# ==========================================

for ax in (ax_top, ax_bottom):

    ax.bar(
        x - bar_width,
        hp_avg.values,
        width=bar_width,
        label="Highest Profit"
    )

    ax.bar(
        x,
        lw_avg.values,
        width=bar_width,
        label="Lowest Weight"
    )

    ax.bar(
        x + bar_width,
        hr_avg.values,
        width=bar_width,
        label="Highest Ratio"
    )


# ==========================================
# 6. SET THE TWO Y-AXIS RANGES
# ==========================================

# Upper section: large profit values
ax_top.set_ylim(100000, 720000)

# Lower section: small profit values
ax_bottom.set_ylim(0, 1000)


# ==========================================
# 7. CREATE THE AXIS BREAK MARKS
# ==========================================

ax_top.spines["bottom"].set_visible(False)
ax_bottom.spines["top"].set_visible(False)

ax_top.tick_params(
    axis="x",
    bottom=False,
    labelbottom=False
)

# Diagonal marks on both sides
d = 0.008

kwargs = dict(
    color="black",
    clip_on=False,
    linewidth=1.2
)

ax_top.plot(
    (-d, +d), (-d, +d),
    transform=ax_top.transAxes,
    **kwargs
)

ax_top.plot(
    (1-d, 1+d), (-d, +d),
    transform=ax_top.transAxes,
    **kwargs
)

ax_bottom.plot(
    (-d, +d), (1-d, 1+d),
    transform=ax_bottom.transAxes,
    **kwargs
)

ax_bottom.plot(
    (1-d, 1+d), (1-d, 1+d),
    transform=ax_bottom.transAxes,
    **kwargs
)


# ==========================================
# 8. LABELS AND FORMATTING
# ==========================================

fig.suptitle(
    "Fractional Knapsack: Average Profit by Instance Family",
    fontsize=15
)

ax_bottom.set_xlabel(
    "Instance family",
    fontsize=12
)

fig.supylabel(
    "Average profit",
    fontsize=12
)

ax_bottom.set_xticks(x)

ax_bottom.set_xticklabels(
    common_families,
    rotation=30,
    ha="right"
)

ax_top.legend(
    fontsize=11,
    loc="upper right"
)

ax_top.grid(axis="y", alpha=0.3)
ax_bottom.grid(axis="y", alpha=0.3)

plt.tight_layout()


# ==========================================
# 9. SAVE AND DISPLAY THE GRAPH
# ==========================================

plt.savefig(
    "graph3_average_profit_by_family.png",
    dpi=300,
    bbox_inches="tight"
)

plt.show()

print("\nGraph successfully saved!")
