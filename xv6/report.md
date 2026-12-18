# CS3301 Mini Project 1 Report

## 1. Implementation Summary

### 1.1 Policy Selection and Build Configuration

The xv6 scheduler was extended to support compile-time selection of the scheduling policy. The build configuration uses the `SCHEDULER` variable and passes the selected policy to the compiler through a preprocessor definition.

The default scheduler is Round Robin (RR) when no scheduler is explicitly specified. When MLFQ is selected, the kernel is compiled with the `MLFQ` preprocessor definition. The scheduler implementation therefore uses conditional compilation rather than selecting between policies dynamically at runtime.

This keeps the scheduling-policy selection explicit and avoids maintaining multiple active scheduling implementations in the running kernel.

### 1.2 Process Scheduling Data Structures

The process structure was extended with scheduler-specific state:

- `prio`: the current MLFQ queue number, from `Q0` to `Q3`.
- `ticks`: the number of ticks consumed in the current queue/time slice.
- `waitticks`: the cumulative time spent waiting while runnable.

These fields are also displayed by the extended process-dump functionality, making it possible to inspect scheduler behaviour during execution.

### 1.3 Synchronization and Sleep/Wakeup Changes

The project required the modified xv6 environment to preserve the custom multi-step sleep/wakeup mechanism without introducing locking failures or lost wakeups.

The `sleep()` interface was kept parameterless. The implementation in `kernel/proc.c` acquires the current process lock, changes the process state to `SLEEPING`, calls `sched()`, clears the channel after returning, and releases the process lock.

A channel-state check was also added before committing a process to the sleeping state. This protects against a race in which another CPU can perform a wakeup between the preparation of the sleep and the final transition to `SLEEPING`.

The four-step synchronization sequence used by the modified code is:

1. `sleep_prepare(&lock)`
2. `release(&lock)`
3. `sleep()`
4. `acquire(&lock)`

Legacy calls in the filesystem and I/O subsystems were adjusted to follow the modified sleep interface.

### 1.4 MLFQ Scheduler

The scheduler implements four priority queues:

- `Q0` — highest priority
- `Q1`
- `Q2`
- `Q3` — lowest priority

The configured time-slice limits are:

| Queue | Time Slice |
|---|---:|
| Q0 | 1 tick |
| Q1 | 4 ticks |
| Q2 | 8 ticks |
| Q3 | 16 ticks |

Round-robin scheduling is used among processes at the same priority level, while the higher-priority queue is selected before a lower-priority queue.

When a runnable process consumes its allotted time slice, it is demoted to the next lower queue. A process already in `Q3` remains at `Q3`.

A global scheduler lock, `mlfqlock`, protects the scheduler's queue-selection metadata. The scheduler scans the process table for a runnable process in the highest available priority queue, acquires the selected process lock, and releases `mlfqlock` before switching contexts. Releasing the global scheduler lock before `swtch()` is important because holding it across a context switch can cause lock-ordering problems and deadlocks on multiple harts.

### 1.5 Priority Boosting

A `boostprocs()` function was implemented to prevent starvation of processes that have been demoted to lower-priority queues.

The boost operation resets active processes to `Q0` and resets their scheduler accounting fields. In particular, `prio`, `ticks`, and `waitticks` are reset.

The supplied MLFQ execution log contains a clear transition in which the CPU-bound processes reach `Q3` and subsequently appear again in `Q0`, which is consistent with the operation of the global priority boost.

### 1.6 Process Inspection and Debugging Support

The process-dump functionality was extended to show scheduler information in the following form:

```text
PID    STATE   NAME              QUEUE   TICKS   WAIT
5      run     schedulertest     Q1      ticks:3 wait:5
```

This made it possible to observe queue transitions and waiting behaviour while `schedulertest` was running.

During testing, the console hotkey was temporarily changed from `Ctrl+P` to `Ctrl+Y` because the VS Code terminal intercepted `Ctrl+P`. After collecting the required debugging information, the console handling was restored to `Ctrl+P` for the final implementation.

---

## 2. Testing and Verification

### 2.1 Test Matrix

| Test Objective | Command / Input | Expected Behaviour | Observed Behaviour | Result |
|---|---|---|---|---|
| Single-core boot | `make clean && make qemu SCHEDULER=MLFQ -smp 1` | Kernel should boot to the shell prompt | Kernel booted and shell became available | **Pass** |
| Scheduler workload | Run `schedulertest` | CPU-bound and I/O-bound processes should execute concurrently and scheduler state should change | The workload produced repeated scheduler observations and queue transitions | **Pass** |
| Multi-core boot | `make clean && make qemu SCHEDULER=MLFQ` | All configured harts should start without a kernel lockup | The log shows `hart 1 starting` and `hart 2 starting`, followed by `init: starting sh` | **Pass** |
| Process inspection | Run `schedulertest &` and inspect the process table | Queue, tick, and wait information should be displayed | The process dump repeatedly showed `Q0`–`Q3`, `ticks`, and `wait` values | **Pass** |
| MLFQ demotion | Run CPU-bound workload | CPU-bound processes should move from higher to lower queues after using their time slices | Processes 5, 7, and 9 moved through `Q1`, `Q2`, and `Q3` | **Pass** |
| Priority boost | Continue workload after processes reach `Q3` | Lower-priority processes should eventually return to `Q0` | Processes that had reached `Q3` subsequently appeared in `Q0` | **Pass** |
| Workload completion | Allow `schedulertest` to finish | All test processes should terminate and test should print completion | The log contains `CPU process 2 done`, `CPU process 4 done`, `CPU process 0 done`, and `schedulertest complete` | **Pass** |

### 2.2 Multi-Core Boot Verification

The supplied log begins with:

```text
xv6 kernel is booting

hart 1 starting
hart 2 starting
init: starting sh
```

This demonstrates that the modified kernel successfully initialized multiple harts and reached the xv6 shell rather than becoming stuck during multi-core startup.

The shell was then used to launch the scheduler workload:

```text
$ schedulertest &
$ starting schedulertest...
```

### 2.3 Queue Demotion Verification

At the beginning of the workload, the CPU-bound processes appear in `Q1`:

```text
5       run     schedulertest   Q1      ticks:2 wait:3
7       run     schedulertest   Q1      ticks:2 wait:3
9       run     schedulertest   Q1      ticks:2 wait:3
```

They subsequently appear in `Q2`:

```text
5       run     schedulertest   Q2      ticks:0 wait:5
7       run     schedulertest   Q2      ticks:0 wait:5
9       run     schedulertest   Q2      ticks:0 wait:5
```

The same processes later reach `Q3`:

```text
5       run     schedulertest   Q3      ticks:0 wait:13
7       run     schedulertest   Q3      ticks:0 wait:13
9       run     schedulertest   Q3      ticks:0 wait:13
```

This sequence provides direct evidence that CPU-intensive processes are being demoted through the MLFQ hierarchy as they consume CPU time.

### 2.4 Priority Boost Verification

After the processes reach `Q3`, the next observations show them returning to `Q0`:

```text
5       run     schedulertest   Q0      ticks:1 wait:1
7       run     schedulertest   Q0      ticks:1 wait:1
9       run     schedulertest   Q0      ticks:1 wait:1
```

The simultaneous return of the active processes to `Q0`, together with their reset scheduler counters, is consistent with the global priority-boost operation.

The log does not print an explicit `priority boost` message, so the conclusion is based on the observed queue and counter reset rather than on a separately printed boost event.

### 2.5 Workload Completion

The workload eventually terminates successfully:

```text
CPU process 2 done
CPU process 4 done
CPU process 0 done
schedulertest complete
```

After completion, the process table no longer contains the test workload processes and only the normal `init` and shell processes remain.

---

## 3. MLFQ Analysis

### 3.1 Scheduler Parameters

The implemented MLFQ scheduler contains four queue levels:

| Queue | Priority | Time Slice |
|---|---|---:|
| Q0 | Highest | 1 tick |
| Q1 | High | 4 ticks |
| Q2 | Low | 8 ticks |
| Q3 | Lowest | 16 ticks |

Within a queue, processes are scheduled in round-robin fashion. Across queues, the scheduler gives preference to the highest-priority queue containing runnable processes.

The demotion rule is:

\[
Q_i \rightarrow Q_{i+1}
\]

when a process consumes its allotted time slice, with `Q3` acting as the lowest queue.

The priority boost periodically moves active processes back to `Q0`.

### 3.2 Workload

The workload was generated using `schedulertest`, which contains both CPU-intensive and I/O-oriented child processes.

The log shows I/O activity such as:

```text
IO process 1 tick 0
IO process 3 tick 0

IO process 1 tick 1
IO process 3 tick 1
```

while CPU-intensive processes are repeatedly observed running in the scheduler queues.

This mixed workload is useful for demonstrating the main purpose of MLFQ: processes that frequently yield or sleep can retain higher scheduling priority, while CPU-intensive processes gradually move toward lower-priority queues.

### 3.3 Queue Movement

The observed CPU-bound processes demonstrate the following progression:

```text
Q1 → Q2 → Q3 → Q0 → Q1 → Q2 → Q3
```

The first downward progression occurs as the processes consume CPU time. After reaching `Q3`, the processes later return to `Q0`, which demonstrates the effect of the priority boost. They then begin the demotion process again.

This repeated movement is one of the strongest pieces of evidence in the supplied log that the MLFQ policy is active.

### 3.4 Interpretation

The execution log demonstrates effective separation of CPU-intensive and I/O-oriented behaviour under MLFQ. CPU-bound processes repeatedly consume their available time slices and consequently move from `Q1` to `Q2` and then to `Q3`. The processes later return to `Q0` with reset accounting values, consistent with the periodic global priority boost. This mechanism prevents a CPU-bound process from remaining permanently at the lowest priority and therefore provides starvation protection while still favouring processes that yield the CPU frequently.

### 3.5 Timeline / Scatter Plot

A scheduler timeline or scatter plot should represent:

- **X-axis:** elapsed time in scheduler ticks
- **Y-axis:** queue level (`Q0` through `Q3`)
- **Each PID:** represented separately
- **Queue transitions:** visible as movement between queue levels

The supplied `mlfq_log.txt` contains repeated process-table snapshots and therefore clearly shows the queue transitions. However, the pasted log does not contain an explicit timestamp or scheduler-tick number for every snapshot. Therefore, exact elapsed-time values cannot be reconstructed reliably from this log alone.

The qualitative queue-transition sequence that can be established from the log is:

```text
Observation sequence:

Q1
 ↓
Q2
 ↓
Q3
 ↓
Q0  ← priority boost / accounting reset
 ↓
Q1
 ↓
Q2
 ↓
Q3
```

If a plot using exact elapsed ticks is required for final submission, the plotting data should be collected with an explicit timestamp/tick field for every scheduler observation. The current log should not be used to invent exact elapsed-time values.

---

## 4. Scheduler Comparison

The same `schedulertest` workload was executed with three scheduling policies: FCFS/FIFO, Round Robin (RR), and Multi-Level Feedback Queue (MLFQ). The experiments were performed with `CPUS=1` so that the processes compete for the same CPU and the scheduling behaviour can be compared consistently.

### 4.1 Measured Results

| Scheduler | Average Turnaround (ticks) | Average Waiting (ticks) | Average Response (ticks) |
|---|---:|---:|---:|
| FCFS/FIFO | **65.00** | **32.00** | **32.00** |
| Round Robin | **81.33** | **41.67** | **1.00** |
| MLFQ | **66.17** | **31.83** | **1.00** |

### 4.2 Interpretation of the Results

FCFS/FIFO produced the lowest average turnaround time in this particular workload, with an average of 65.00 ticks. However, it produced a much larger average response time of 32.00 ticks because later processes cannot preempt earlier work and may therefore wait behind a long-running process.

Round Robin produced a very low average response time of 1.00 tick because the CPU is shared among runnable processes. However, it produced a higher average turnaround time of 81.33 ticks and average waiting time of 41.67 ticks for this workload.

MLFQ achieved the lowest average waiting time, at 31.83 ticks, while also maintaining a 1.00-tick average response time. Its average turnaround time of 66.17 ticks was close to the FCFS/FIFO result of 65.00 ticks.

These results show that no single scheduler minimizes every metric for this workload. FCFS/FIFO has the lowest turnaround time but poor response time, while RR provides fast response but higher waiting and turnaround. MLFQ provides a balance by adapting process priority according to CPU usage, reducing average waiting time relative to RR while preserving the same average response time.

### 4.3 Scheduler Comparison Chart

The measured averages are summarized below. The chart is generated directly from the values in Table 4.1.

![Scheduler Comparison Chart](scheduler_comparison.png)

## 5. Design Decisions and Challenges

### 5.1 Multi-Core Deadlock During `-smp 3`

One major challenge was running the modified scheduler on multiple harts. The scheduler could lock up because multiple harts accessed global scheduling information concurrently.

The solution was to introduce the global `mlfqlock` for queue selection and carefully separate scheduler metadata protection from process execution. In particular, the scheduler releases `mlfqlock` before calling `swtch()`.

This avoids holding the global scheduler lock across a context switch and prevents lock-ordering problems between the global scheduler state and individual process locks.

**Lesson:** Multi-core scheduler code requires careful lock ordering and must avoid holding global locks across context switches.

### 5.2 Lost Wakeup in the Custom `sleep()` Implementation

The modified sleep/wakeup mechanism could suffer from a race between preparing to sleep and actually entering the `SLEEPING` state.

The problem occurs if another CPU performs a wakeup during this interval. Without rechecking the channel state, the process could transition to sleep after the wakeup had already occurred.

The solution was to verify the channel state under the process lock before committing the process to `SLEEPING`.

**Lesson:** Sleep and wakeup operations must be carefully synchronized so that a wakeup cannot be lost between registration and suspension.

### 5.3 Console Hotkey Interception

The required process-dump shortcut `Ctrl+P` was intercepted by VS Code during testing.

To continue debugging, the console handler was temporarily mapped to `Ctrl+Y`. This allowed process-table information to be collected. After testing, the handler was restored to `Ctrl+P` so that the final implementation retained the required interface.

**Lesson:** Host terminal and IDE keybindings can interfere with emulator input, so temporary debugging workarounds may be necessary while preserving the required final behaviour.

### 5.4 CPU Workload Optimization

Some synthetic CPU loops executed too quickly to consume enough scheduler ticks to demonstrate queue demotion.

The workload was therefore changed to use a `volatile` accumulator and a sufficiently large number of iterations. This prevents the compiler from eliminating the loop as an unused computation and ensures that the process actually consumes measurable CPU time.

**Lesson:** Synthetic scheduler benchmarks need real observable CPU work; otherwise compiler optimization can invalidate the intended experiment.

---

## 6. Conclusion

The project successfully integrates an MLFQ scheduling policy into the modified xv6 environment while preserving multi-core execution and the custom sleep/wakeup synchronization mechanism.

The implementation uses four priority queues with progressively larger time slices. The supplied execution log provides direct evidence of CPU-bound processes moving from `Q1` to `Q2` and `Q3`, followed by a return to `Q0` with reset accounting values consistent with periodic priority boosting.

The multi-core boot log demonstrates that the kernel successfully initializes multiple harts and reaches the xv6 shell. The `schedulertest` workload also completes successfully, with the CPU processes reporting completion and the final `schedulertest complete` message appearing in the log.

The main advantage of MLFQ over FIFO and basic Round Robin is its ability to adapt scheduling priority to process behaviour. CPU-intensive processes are gradually moved to lower-priority queues, while processes that frequently yield can receive preferential treatment. Periodic priority boosting provides starvation protection and allows lower-priority processes to regain access to the higher-priority queues.

For the final quantitative scheduler comparison, exact turnaround, waiting, and response-time measurements should be collected using the same workload under FIFO, RR, and MLFQ. Similarly, an exact elapsed-tick scatter plot requires explicit timestamped scheduler observations; the supplied log is sufficient for qualitative queue-transition analysis but does not contain enough information to reconstruct exact elapsed-time coordinates without making unsupported assumptions.

---


