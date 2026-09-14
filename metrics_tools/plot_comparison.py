#!/usr/bin/env python3
import csv
import matplotlib.pyplot as plt

rows = []
with open("scheduler_averages.csv", newline="") as f:
    rows = list(csv.DictReader(f))

order = ["FIFO", "RR", "MLFQ"]
rows = [r for name in order for r in rows if r["scheduler"] == name]

schedulers = [r["scheduler"] for r in rows]
turnaround = [float(r["avg_turnaround"]) for r in rows]
waiting = [float(r["avg_waiting"]) for r in rows]
response = [float(r["avg_response"]) for r in rows]

# One chart with grouped bars for the three required metrics.
x = range(len(schedulers))
width = 0.24

plt.figure(figsize=(9, 6))
plt.bar([i - width for i in x], turnaround, width=width, label="Turnaround Time")
plt.bar(x, waiting, width=width, label="Waiting Time")
plt.bar([i + width for i in x], response, width=width, label="Response Time")

plt.xticks(list(x), schedulers)
plt.xlabel("Scheduler")
plt.ylabel("Average time (ticks)")
plt.title("FIFO vs Round Robin vs MLFQ")
plt.legend()
plt.grid(axis="y", linestyle="--", alpha=0.4)
plt.tight_layout()
plt.savefig("scheduler_comparison.png", dpi=300)
plt.show()
