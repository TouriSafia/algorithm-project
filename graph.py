import pandas as pd
import matplotlib.pyplot as plt
import os

df = pd.read_csv("backup_benchmark.csv")

os.makedirs("graphs", exist_ok=True)

df["n"] = pd.to_numeric(df["n"], errors="coerce")

time_columns = ["recursive_dfs_exTime", "iterative_dfs_exTime"]

for col in time_columns:
    df[col] = pd.to_numeric(df[col], errors="coerce")

# 1. Execution Time – Line Graph
avg_time = df.groupby("n")[time_columns].mean()

plt.figure(figsize=(10, 6))
plt.plot(avg_time.index, avg_time["recursive_dfs_exTime"],
         marker="o", label="Recursive DFS")
plt.plot(avg_time.index, avg_time["iterative_dfs_exTime"],
         marker="s", label="Iterative DFS")

plt.title("Average Execution Time")
plt.xlabel("Number of Items (n)")
plt.ylabel("Execution Time (ms)")
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.savefig("graphs/execution_time_line.png")
plt.close()

# 2. Completed Instances – Line Graph
completed = pd.DataFrame({
    "Recursive DFS": df.groupby("n")["recursive_dfs_exTime"].count(),
    "Iterative DFS": df.groupby("n")["iterative_dfs_exTime"].count()
})

plt.figure(figsize=(10, 6))
plt.plot(completed.index, completed["Recursive DFS"],
         marker="o", label="Recursive DFS")
plt.plot(completed.index, completed["Iterative DFS"],
         marker="s", label="Iterative DFS")

plt.title("Number of Completed Instances")
plt.xlabel("Number of Items (n)")
plt.ylabel("Completed Instances")
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.savefig("graphs/completed_instances_line.png")
plt.close()

# 3. Memory Usage – Line Graph
df["memory_mb"] = pd.to_numeric(df["memory_mb"], errors="coerce")
memory = df.groupby("n")["memory_mb"].mean()

plt.figure(figsize=(10, 6))
plt.plot(memory.index, memory.values, marker="o")

plt.title("Average Memory Usage")
plt.xlabel("Number of Items (n)")
plt.ylabel("Memory (MB)")
plt.grid(True)
plt.tight_layout()
plt.savefig("graphs/memory_line.png")
plt.close()

print("All line graphs generated successfully!")
