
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
# 2. CALCULATE AVERAGE EXECUTION TIME
# ==========================================

# Group instances by their number of items (n)
# Then calculate the average execution time for each n.

hp_avg = highest_profit.groupby("n")[["average_time_us"]].mean()
lw_avg = lowest_weight.groupby("n")[["average_time_us"]].mean()
hr_avg = highest_ratio.groupby("n")[["average_time_us"]].mean()


# Keep only dataset sizes present in all three files
common_n = sorted(
    set(hp_avg.index) &
    set(lw_avg.index) &
    set(hr_avg.index)
)

hp_avg = hp_avg.loc[common_n]
lw_avg = lw_avg.loc[common_n]
hr_avg = hr_avg.loc[common_n]


# ==========================================
# 3. CONVERT MICROSECONDS TO MILLISECONDS
# ==========================================

hp_ms = hp_avg.values.flatten() / 1000
lw_ms = lw_avg.values.flatten() / 1000
hr_ms = hr_avg.values.flatten() / 1000

n = np.array(common_n, dtype=float)


# ==========================================
# 4. CALCULATE THEORETICAL O(n log n)
# ==========================================

# Theoretical complexity function

theoretical_raw = n * np.log2(n)

# Calculate a scaling factor to make the
# theoretical curve visually comparable
# with the experimental execution times.

average_measured = (hp_ms + lw_ms + hr_ms) / 3

scale = np.dot(
    theoretical_raw,
    average_measured
) / np.dot(
    theoretical_raw,
    theoretical_raw
)

theoretical_ms = scale * theoretical_raw


# ==========================================
# 5. DISPLAY THE RESULTS
# ==========================================

print("\nAVERAGE EXECUTION TIME (MILLISECONDS)")
print("-" * 65)

print(
    f"{'n':>10} "
    f"{'Highest Profit':>15} "
    f"{'Lowest Weight':>15} "
    f"{'Highest Ratio':>15}"
)

print("-" * 65)

for i in range(len(n)):
    print(
        f"{int(n[i]):>10} "
        f"{hp_ms[i]:>15.4f} "
        f"{lw_ms[i]:>15.4f} "
        f"{hr_ms[i]:>15.4f}"
    )


# ==========================================
# 6. CREATE THE GRAPH
# ==========================================

plt.figure(figsize=(12, 7))

# Experimental curves

plt.plot(
    n,
    hp_ms,
    marker="o",
    linewidth=2,
    markersize=7,
    label="Highest Profit"
)

plt.plot(
    n,
    lw_ms,
    marker="o",
    linewidth=2,
    markersize=7,
    label="Lowest Weight"
)

plt.plot(
    n,
    hr_ms,
    marker="o",
    linewidth=2,
    markersize=7,
    label="Highest Ratio"
)

# Theoretical complexity curve

plt.plot(
    n,
    theoretical_ms,
    linestyle="--",
    color="black",
    linewidth=2,
    label="Theoretical O(n log n)"
)


# ==========================================
# 7. GRAPH LABELS AND FORMATTING
# ==========================================

plt.title(
    " A graph comparing the three greedy strategies execution time and theoretical for Fractional Knapsack.",
    fontsize=15
)

plt.xlabel(
    "Number of items (n)",
    fontsize=12
)

plt.ylabel(
    "Average execution time (milliseconds)",
    fontsize=12
)

plt.legend(fontsize=11)

plt.grid(True, alpha=0.3)

plt.tight_layout()


# ==========================================
# 8. SAVE AND DISPLAY THE GRAPH
# ==========================================

plt.savefig(
    "graph1_execution_time_vs_n.png",
    dpi=300,
    bbox_inches="tight"
)

plt.show()

print("\nGraph successfully saved!")
