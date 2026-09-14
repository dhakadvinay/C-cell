import matplotlib.pyplot as plt
import re

# Dictionary to store lists of (time_tick, queue_level) for each PID
process_data = {}
current_time = 0

# Parse the log file
with open('mlfq_log.txt', 'r') as file:
    for line in file:
        # Looking for lines like: "6  run  name  Q2  ticks:4 wait:12"
        match = re.search(r'(\d+)\s+\w+\s+\w+\s+Q(\d+)', line)
        if match:
            pid = int(match.group(1))
            queue = int(match.group(2))
            
            if pid not in process_data:
                process_data[pid] = {'x': [], 'y': []}
                
            process_data[pid]['x'].append(current_time)
            process_data[pid]['y'].append(queue)
            current_time += 1 # Increment fake timeline for scatter spread

# Setup the plot
plt.figure(figsize=(10, 6))

colors = ['b', 'g', 'r', 'c', 'm', 'y', 'k']
color_idx = 0

for pid, data in process_data.items():
    # Only plot the child processes from the test (usually PIDs > 3)
    if pid > 2: 
        plt.scatter(data['x'], data['y'], label=f'Process {pid}', color=colors[color_idx % len(colors)], s=50)
        color_idx += 1

# Formatting to match assignment requirements
plt.yticks([0, 1, 2, 3], ['Q0', 'Q1', 'Q2', 'Q3'])
plt.gca().invert_yaxis() # Put Q0 at the top, Q3 at the bottom
plt.xlabel('Timeline (Sample Instances)')
plt.ylabel('Queue Level')
plt.title('MLFQ Scheduler Process Demotion')
plt.legend()
plt.grid(True, linestyle='--', alpha=0.6)

# Add the mandatory watermark
plt.text(current_time/2, 1.5, "vinaydhakad@students.iiit.ac.in", 
         alpha=0.15, fontsize=24, color='gray', 
         ha='center', va='center', rotation=15)

plt.tight_layout()
plt.savefig('mlfq_plot.png', dpi=300)
plt.show()