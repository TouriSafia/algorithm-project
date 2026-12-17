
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
# 2. CALCULATE AVERAGE PROFIT
# ==========================================

# Group instances by n and calculate mean total profit.

hp_avg = highest_profit.groupby("n")[["total_profit"]].mean()
lw_avg = lowest_weight.groupby("n")[["total_profit"]].mean()
hr_avg = highest_ratio.groupby("n")[["total_profit"]].mean()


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
# 3. EXTRACT THE AVERAGE PROFIT VALUES
# ==========================================

hp_profit = hp_avg.values.flatten()
lw_profit = lw_avg.values.flatten()
hr_profit = hr_avg.values.flatten()

n = np.array(common_n, dtype=int)


# ==========================================
# 4. DISPLAY THE RESULTS
# ==========================================

print("\nAVERAGE PROFIT")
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
        f"{n[i]:>10} "
        f"{hp_profit[i]:>15.2f} "
        f"{lw_profit[i]:>15.2f} "
        f"{hr_profit[i]:>15.2f}"
    )


# ==========================================
# 5. CREATE THE GRAPH
# ==========================================

plt.figure(figsize=(12, 7))

plt.plot(
    n,
    hp_profit,
    marker="o",
    linewidth=2,
    markersize=7,
    label="Highest Profit"
)

plt.plot(
    n,
    lw_profit,
    marker="o",
    linewidth=2,
    markersize=7,
    label="Lowest Weight"
)

plt.plot(
    n,
    hr_profit,
    marker="o",
    linewidth=2,
    markersize=7,
    label="Highest Ratio"
)


# ==========================================
# 6. GRAPH LABELS AND FORMATTING
# ==========================================

plt.title(
    " A graph comparing the total profit made across the three strategies for Fractional Knapsack.",
    fontsize=15
)

plt.xlabel(
    "Number of items (n)",
    fontsize=12
)

plt.ylabel(
    "Average profit",
    fontsize=12
)

plt.legend(fontsize=11)

plt.grid(True, alpha=0.3)

plt.tight_layout()


# ==========================================
# 7. SAVE AND DISPLAY THE GRAPH
# ==========================================

plt.savefig(
    "graph222_average_profit_vs_n.png",
    dpi=300,
    bbox_inches="tight"
)

plt.show()

print("\nGraph successfully saved!")
