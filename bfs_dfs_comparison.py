

import pandas as pd
import matplotlib.pyplot as plt
import os

# =====================================
# 1. READ BFS RESULTS
# =====================================

bfs = pd.read_csv("bfs_results.csv")

bfs.columns = bfs.columns.str.strip()

bfs["n"] = pd.to_numeric(bfs["n"], errors="coerce")
bfs["avg_time_ms"] = pd.to_numeric(
    bfs["avg_time_ms"], errors="coerce"
)

bfs["status"] = bfs["status"].astype(str).str.strip().str.upper()

# Keep successful BFS executions
bfs_success = bfs[bfs["status"] == "OK"].copy()

# Convert milliseconds to seconds
bfs_time = (
    bfs_success.groupby("n")["avg_time_ms"].mean() / 1000
)

# =====================================
# 2. READ DFS RESULTS
# =====================================

dfs = pd.read_csv("all_tests_results.csv")

dfs.columns = dfs.columns.str.strip()

dfs["N"] = pd.to_numeric(dfs["N"], errors="coerce")
dfs["Time_Seconds"] = pd.to_numeric(
    dfs["Time_Seconds"], errors="coerce"
)

dfs["Status"] = dfs["Status"].astype(str).str.strip().str.upper()

# Keep completed DFS executions only
dfs_success = dfs[dfs["Status"] == "COMPLETED"].copy()

dfs_time = (
    dfs_success.groupby("N")["Time_Seconds"].mean()
)

# =====================================
# 3. COMBINE BFS AND DFS
# =====================================

comparison = pd.concat(
    [bfs_time.rename("BFS"), dfs_time.rename("DFS")],
    axis=1
).sort_index()

print("\n========== BFS vs DFS RESULTS ==========")
print(comparison.to_string())

os.makedirs("comparison_graphs", exist_ok=True)

comparison.to_csv(
    "comparison_graphs/BFS_DFS_comparison.csv"
)

# =====================================
# 4. FIGURE 1: EXECUTION TIME
# =====================================

valid = comparison.dropna()

plt.figure(figsize=(10, 6))

plt.plot(
    valid.index,
    valid["BFS"],
    marker="o",
    color="blue",
    linewidth=2,
    label="BFS"
)

plt.plot(
    valid.index,
    valid["DFS"],
    marker="s",
    color="red",
    linewidth=2,
    label="DFS"
)

plt.xlabel("Number of Items (n)")
plt.ylabel("Average Execution Time (seconds)")

plt.title("BFS vs DFS: Execution Time Comparison")

plt.grid(True, linestyle="--", alpha=0.5)
plt.legend()
plt.tight_layout()

plt.savefig(
    "comparison_graphs/Figure3_BFS_vs_DFS_Time.png",
    dpi=300
)

plt.close()

# =====================================
# 5. FIGURE 2: SUCCESSFUL INSTANCES
# =====================================

success_counts = pd.DataFrame({
    "BFS": bfs_success.groupby("n").size(),
    "DFS": dfs_success.groupby("N").size()
}).fillna(0).sort_index()

success_counts.plot(
    kind="bar",
    figsize=(11, 6),
    color=["blue", "red"]
)

plt.xlabel("Number of Items (n)")
plt.ylabel("Number of Successful Instances")

plt.title("BFS vs DFS: Successful Instances")
plt.xticks(rotation=45)
plt.grid(axis="y", alpha=0.5)
plt.legend()
plt.tight_layout()

plt.savefig(
    "comparison_graphs/Figure4_BFS_vs_DFS_Success.png",
    dpi=300
)

plt.close()

# =====================================
# 6. FINAL RESULTS
# =====================================

print("\nComparison completed successfully!")

print("\nGenerated files:")
print("1. Figure3_BFS_vs_DFS_Time.png")
print("2. Figure4_BFS_vs_DFS_Success.png")
print("3. BFS_DFS_comparison.csv")

print("\nCheck the comparison_graphs folder.")
