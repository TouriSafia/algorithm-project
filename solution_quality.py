
import pandas as pd

# 1. Read the three summary files
hp = pd.read_csv("highest_profit_summary.csv")
lw = pd.read_csv("lowest_weight_summary.csv")
hr = pd.read_csv("highest_ratio_summary.csv")

# 2. Keep the columns needed for comparison
keys = ["dataset", "n", "instance_id", "family", "replicate"]

hp = hp[keys + ["total_profit"]].rename(
    columns={"total_profit": "highest_profit"}
)

lw = lw[keys + ["total_profit"]].rename(
    columns={"total_profit": "lowest_weight"}
)

hr = hr[keys + ["total_profit"]].rename(
    columns={"total_profit": "highest_ratio"}
)

# 3. Match the results of the same instances
results = hp.merge(lw, on=keys, validate="one_to_one")
results = results.merge(hr, on=keys, validate="one_to_one")

# 4. Calculate profit differences
results["HP_profit_gap"] = (
    results["highest_ratio"] - results["highest_profit"]
)

results["LW_profit_gap"] = (
    results["highest_ratio"] - results["lowest_weight"]
)

# 5. Calculate percentage differences
results["HP_gap_percent"] = (
    results["HP_profit_gap"] / results["highest_ratio"] * 100
)

results["LW_gap_percent"] = (
    results["LW_profit_gap"] / results["highest_ratio"] * 100
)

# 6. Save detailed results for every instance
results.to_csv("solution_quality_details.csv", index=False)

# 7. Calculate average differences
summary = pd.DataFrame([
    {
        "strategy": "Highest Profit",
        "average_profit_gap": results["HP_profit_gap"].mean(),
        "average_gap_percent": results["HP_gap_percent"].mean()
    },
    {
        "strategy": "Lowest Weight",
        "average_profit_gap": results["LW_profit_gap"].mean(),
        "average_gap_percent": results["LW_gap_percent"].mean()
    }
])

summary.to_csv("solution_quality_summary.csv", index=False)

print("\nSOLUTION QUALITY COMPARISON")
print(summary.to_string(index=False))

print("\nFiles created successfully!")
