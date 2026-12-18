# xv6 MLFQ Scheduler — CS3301 Mini Project 1

This repository contains the implementation of a **Multi-Level Feedback Queue (MLFQ) scheduler** for the **xv6 RISC-V operating system**, developed for **CS3301 Mini Project 1**.

The default xv6 Round Robin scheduler has been extended with a four-level MLFQ policy that supports multi-core execution, priority demotion, periodic priority boosting, scheduler-state inspection, and synchronization fixes for the modified sleep/wakeup mechanism.

## Features Implemented

- **Compile-Time Scheduler Selection**  
  The scheduler can be selected at build time using the `SCHEDULER` variable. For example:
  - `SCHEDULER=RR` for Round Robin
  - `SCHEDULER=MLFQ` for MLFQ

- **Four Priority Queues**  
  Runnable processes are organized into four queues:
  - `Q0` — highest priority
  - `Q1`
  - `Q2`
  - `Q3` — lowest priority

- **Tiered Time Slices**
  - `Q0`: 1 tick
  - `Q1`: 4 ticks
  - `Q2`: 8 ticks
  - `Q3`: 16 ticks

- **Priority Demotion**  
  CPU-bound processes that consume their complete time slice are moved to the next lower-priority queue. This allows processes that frequently yield the CPU to receive higher priority.

- **Periodic Priority Boosting**  
  Every 48 ticks, active processes are boosted back to `Q0`. This prevents processes in lower-priority queues from being starved.

- **Multi-Core Synchronization**  
  A dedicated `mlfqlock` protects scheduler queue selection and related scheduler metadata. The lock is released before `swtch()` so that a global scheduler lock is not held across a context switch.

- **Lost-Wakeup Prevention**  
  The modified sleep/wakeup mechanism includes synchronization checks around `sleep_prepare()` and `sleep()` to avoid races in which a process could miss a wakeup.

- **Process-State Inspection**  
  The process dump displays PID, process state, process name, current queue, ticks consumed, and waiting ticks. The console shortcut is `Ctrl+P`.

- **Scheduler Metrics**  
  The modified kernel records arrival, first-run, finish, turnaround, waiting, and response-time information for the scheduler comparison experiments.

## MLFQ Configuration

The scheduler uses the following queue hierarchy:

| Queue | Priority | Time Slice |
|---|---|---:|
| Q0 | Highest | 1 tick |
| Q1 | High | 4 ticks |
| Q2 | Low | 8 ticks |
| Q3 | Lowest | 16 ticks |

A process moves from `Qi` to `Qi+1` when it exhausts its time slice, with `Q3` acting as the lowest queue. The periodic priority boost returns active processes to `Q0`.

## How to Build and Run

### MLFQ on 3 CPU cores

From the `xv6` directory:

```bash
make clean
make qemu SCHEDULER=MLFQ CPUS=3
```

### MLFQ on 1 CPU core

A single CPU is useful for observing scheduling behaviour and for comparing scheduler metrics consistently:

```bash
make clean
make qemu SCHEDULER=MLFQ CPUS=1
```

### Default Round Robin

```bash
make clean
make qemu SCHEDULER=RR CPUS=1
```

If `SCHEDULER` is omitted, the project uses the default scheduler configured by the Makefile.

## How to Test

A custom user-space workload, `schedulertest`, is included to exercise both CPU-bound and I/O-oriented behaviour.

After booting xv6, run:

```text
$ schedulertest
```

For background execution and process inspection:

```text
$ schedulertest &
```

While the workload is running, press:

```text
Ctrl+P
```

to display the current process table.

The scheduler output can be used to observe processes moving through the MLFQ queues and returning to `Q0` after a priority boost.

## Generating the MLFQ Plot

The repository contains the raw scheduler log and Python plotting script:

- `mlfq_log.txt`
- `plot_mlfq.py`

Generate the MLFQ visualization with:

```bash
python3 plot_mlfq.py
```

This produces:

```text
mlfq_plot.png
```

The plot is used to visualize queue-level changes of the scheduler's processes.

## Scheduler Comparison

The same `schedulertest` workload was used to compare FCFS/FIFO, Round Robin, and MLFQ with `CPUS=1`.

Measured averages:

| Scheduler | Avg. Turnaround (ticks) | Avg. Waiting (ticks) | Avg. Response (ticks) |
|---|---:|---:|---:|
| FCFS/FIFO | 65.00 | 32.00 | 32.00 |
| Round Robin | 81.33 | 41.67 | 1.00 |
| MLFQ | 66.17 | 31.83 | 1.00 |

The comparison chart is stored as:

```text
scheduler_comparison.png
```

These results show that, for this workload, FCFS/FIFO achieved the lowest average turnaround time, while MLFQ achieved the lowest average waiting time and matched Round Robin's average response time.

## Key Files

### xv6

- `Makefile` — scheduler selection and CPU configuration
- `kernel/proc.h` — scheduler-related process fields
- `kernel/proc.c` — scheduler implementation, priority boosting, process metrics, and process dump
- `kernel/console.c` — console handling for `Ctrl+P`
- `user/schedulertest.c` — mixed CPU-bound and I/O-oriented workload

### Project-Level Files

- `plot_mlfq.py` — MLFQ plot-generation script
- `mlfq_log.txt` — recorded MLFQ scheduler observations
- `mlfq_plot.png` — MLFQ queue-transition visualization
- `scheduler_comparison.png` — FIFO/RR/MLFQ metric comparison chart
- `report.md` — project report
- `AI-usage/` — AI usage documentation
- `c-shell/` — C shell implementation
- `metrics_tools/` — scheduler metric and plotting utilities

## Testing Summary

The implementation was tested for:

- xv6 boot with multiple harts
- MLFQ execution on a single CPU
- MLFQ execution on multiple CPUs
- CPU-bound and I/O-bound process interaction
- Queue demotion from higher to lower priorities
- Periodic priority boosting
- Process-table inspection with `Ctrl+P`
- Successful completion of `schedulertest`
- FIFO/RR/MLFQ scheduler metric collection

## Repository Structure

```text
mini-project1/
├── xv6/
├── c-shell/
├── AI-usage/
├── metrics_tools/
├── README.md
├── report.md
├── plot_mlfq.py
├── mlfq_log.txt
├── mlfq_plot.png
├── scheduler_comparison.png
└── test-xv6.py
```

## Documentation

For detailed implementation decisions, testing results, MLFQ analysis, and scheduler comparison, see:

```text
report.md
```

AI-assisted development and the corresponding documentation are contained in:

```text
AI-usage/
```
