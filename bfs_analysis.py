
import pandas as pd
import matplotlib.pyplot as plt
import os

# ==========================================
# 1. Read BFS CSV file
# ==========================================

CSV_FILE = "bfs_results.csv"

df = pd.read_csv(CSV_FILE)
df.columns = df.columns.str.strip()

# Convert columns to numeric
df["n"] = pd.to_numeric(df["n"], errors="coerce")
df["avg_time_ms"] = pd.to_numeric(
    df["avg_time_ms"], errors="coerce"
)
df["process_rss_mb"] = pd.to_numeric(
    df["process_rss_mb"], errors="coerce"
)

# Normalize status
df["status"] = df["status"].astype(str).str.strip().str.upper()

# Create output folder
os.makedirs("bfs_analysis", exist_ok=True)

# ==========================================
# 2. Figure 1: Execution Time vs N
# ==========================================

success = df[df["status"] == "OK"].copy()

time_data = (
    success.groupby("n")["avg_time_ms"]
    .mean()
    .dropna()
    .reset_index()
)

plt.figure(figsize=(10, 6))

plt.plot(
    time_data["n"],
    time_data["avg_time_ms"],
    marker="o",
    color="blue",
    linewidth=2,
    markersize=7,
    label="BFS"
)

plt.xlabel("Number of Items (n)", fontsize=12)
plt.ylabel("Average Execution Time (ms)", fontsize=12)
plt.title(
    "Figure 1. BFS Execution Time vs Number of Items",
    fontsize=13
)

plt.grid(True, linestyle="--", alpha=0.6)
plt.legend()
plt.tight_layout()

plt.savefig(
    "bfs_analysis/Figure1_BFS_Time_vs_N.png",
    dpi=300
)

plt.close()

# ==========================================
# 3. Figure 2: Memory Consumption vs N
# ==========================================

memory_data = (
    df.groupby("n")["process_rss_mb"]
    .mean()
    .dropna()
    .reset_index()
)

plt.figure(figsize=(10, 6))

plt.plot(
    memory_data["n"],
    memory_data["process_rss_mb"],
    marker="o",
    color="orange",
    linewidth=2,
    markersize=7,
    label="BFS"
)

plt.xlabel("Number of Items (n)", fontsize=12)
plt.ylabel("Average Memory Consumption (MB)", fontsize=12)
plt.title(
    "Figure 2. BFS Memory Consumption According to the Number of Items",
    fontsize=12
)

plt.grid(True, linestyle="--", alpha=0.6)
plt.legend()
plt.tight_layout()

plt.savefig(
    "bfs_analysis/Figure2_BFS_Memory_vs_N.png",
    dpi=300
)

plt.close()

# ==========================================
# 4. Finish
# ==========================================

print("\nGraphs generated successfully!")

print("1. Figure1_BFS_Time_vs_N.png")
print("2. Figure2_BFS_Memory_vs_N.png")

print("\nCheck the bfs_analysis folder.")


