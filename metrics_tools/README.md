# Scheduler comparison measurement

The current repository already contains the MLFQ plot and plotting script, but the numerical FIFO/RR/MLFQ comparison values are not present in the submitted ZIP. Also, `plot_mlfq.py` currently advances a fabricated "sample instance" counter instead of reading an elapsed tick from the kernel.

The included `scheduler_metrics.diff` adds:
- process arrival tick
- first-dispatch tick
- finish tick
- accumulated ready-queue waiting time
- automatic `METRIC ...` lines
- `SCHED_TICK ...` in `procdump()`
- ready-queue accounting for both RR and MLFQ

## 1. Apply the instrumentation

From the project root:

```bash
cd xv6
patch -p0 < ../metrics_tools/scheduler_metrics.diff
```

The patch was generated against the submitted `xv6/kernel/proc.c` and `xv6/kernel/proc.h`.

## 2. Run the same workload under RR and MLFQ

Use the same `user/schedulertest.c` workload for every scheduler.

For Round Robin:

```bash
make clean
make qemu SCHEDULER=RR
```

At the xv6 prompt:

```text
schedulertest
```

Save the QEMU output as `rr.out`.

For MLFQ:

```bash
make clean
make qemu SCHEDULER=MLFQ
```

At the xv6 prompt:

```text
schedulertest
```

Save the QEMU output as `mlfq.out`.

## 3. FIFO requirement

The current submitted `xv6/Makefile` only defines the modified MLFQ path and the default RR path. It does **not** contain a FIFO scheduler implementation.

The assignment says FIFO is the scheduler from the earlier DIY/previous work. Therefore, run the exact same `schedulertest` against your already-working FIFO implementation from that earlier work and save its output as `fifo.out`.

Do not compile the current repository with `SCHEDULER=FIFO` unless your FIFO scheduler code is actually present; in the current ZIP it is not.

## 4. Produce the averages

After obtaining the three output files:

```bash
cd ..
python3 metrics_tools/collect_comparison.py fifo.out rr.out mlfq.out
```

This produces:

```text
scheduler_metrics.csv
scheduler_averages.csv
```

and prints the table to the terminal.

## 5. Create the comparison chart

```bash
python3 metrics_tools/plot_comparison.py
```

This creates:

```text
scheduler_comparison.png
```

## 6. What to put in report.md

Replace the placeholder comparison rows with the three measured averages.

Then write 5–8 sentences explaining the observed trade-offs. Use the actual numbers produced by the measurement script; do not replace them with qualitative claims if the measured results show something different.

## Important correction

The existing MLFQ source currently increments `waitticks` while a process is `RUNNING`. That field is therefore not a valid total ready-queue waiting-time metric for the cross-scheduler comparison. The measurement instrumentation above uses a separate `wait_time` field based on transitions into and out of the `RUNNABLE` state, matching the assignment's definition of Waiting Time.
