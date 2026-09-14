import matplotlib.pyplot as plt
import re

process_data = {}
current_tick = None

with open("mlfq_log.txt", "r", encoding="utf-8", errors="replace") as file:
    for line in file:
        tick_match = re.search(r"SCHED_TICK\s+(\d+)", line)
        if tick_match:
            current_tick = int(tick_match.group(1))
            continue

        match = re.search(r"^\s*(\d+)\s+\w+\s+\w+\s+Q(\d+)", line)
        if match and current_tick is not None:
            pid = int(match.group(1))
            queue = int(match.group(2))
            if pid > 2:
                process_data.setdefault(pid, {"x": [], "y": []})
                process_data[pid]["x"].append(current_tick)
                process_data[pid]["y"].append(queue)

plt.figure(figsize=(10, 6))

for pid in sorted(process_data):
    data = process_data[pid]
    plt.scatter(data["x"], data["y"], label=f"Process {pid}", s=50)

plt.yticks([0, 1, 2, 3], ["Q0", "Q1", "Q2", "Q3"])
plt.gca().invert_yaxis()
plt.xlabel("Elapsed time (timer ticks)")
plt.ylabel("Queue Level")
plt.title("MLFQ Scheduler Process Demotion and Priority Boosting")
plt.axvline(48, linestyle="--", alpha=0.4, label="48-tick boost")
plt.grid(True, linestyle="--", alpha=0.35)
plt.legend()
plt.tight_layout()
plt.savefig("mlfq_plot_ticks.png", dpi=300)
plt.show()
