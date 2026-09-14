#!/usr/bin/env python3
"""
Collect/compare scheduler metrics emitted by the instrumented xv6 kernel.

Expected kernel line:
METRIC pid=5 name=schedulertest arrival=10 first=12 finish=120 turnaround=110 waiting=24 response=2

Usage:
  python3 collect_comparison.py rr.out mlfq.out fifo.out

The scheduler name is taken from each filename:
  * filenames containing 'fifo' -> FIFO
  * filenames containing 'rr'   -> RR
  * filenames containing 'mlfq' -> MLFQ
"""
from __future__ import annotations
import csv
import re
import sys
from pathlib import Path

PATTERN = re.compile(
    r"METRIC\s+pid=(\d+)\s+name=(\S+)\s+arrival=(\d+)\s+"
    r"first=(\d+)\s+finish=(\d+)\s+turnaround=(\d+)\s+"
    r"waiting=(\d+)\s+response=(\d+)"
)

def scheduler_from_name(path: Path) -> str:
    s = path.stem.lower()
    if "mlfq" in s:
        return "MLFQ"
    if "fifo" in s:
        return "FIFO"
    if re.search(r"(^|[_-])rr($|[_-])", s) or s == "rr":
        return "RR"
    raise ValueError(
        f"Cannot infer scheduler from {path.name}. "
        "Rename files to include fifo, rr, or mlfq."
    )

def parse_file(path: Path):
    rows = []
    text = path.read_text(errors="replace")
    sched = scheduler_from_name(path)
    for m in PATTERN.finditer(text):
        rows.append({
            "scheduler": sched,
            "pid": int(m.group(1)),
            "name": m.group(2),
            "arrival": int(m.group(3)),
            "first": int(m.group(4)),
            "finish": int(m.group(5)),
            "turnaround": int(m.group(6)),
            "waiting": int(m.group(7)),
            "response": int(m.group(8)),
        })
    return rows

def main():
    if len(sys.argv) < 4:
        print("Usage: python3 collect_comparison.py fifo.out rr.out mlfq.out")
        sys.exit(2)

    all_rows = []
    for raw in sys.argv[1:]:
        path = Path(raw)
        if not path.exists():
            print(f"ERROR: file not found: {path}", file=sys.stderr)
            sys.exit(1)
        all_rows.extend(parse_file(path))

    if not all_rows:
        print("ERROR: no METRIC lines found.", file=sys.stderr)
        sys.exit(1)

    # Keep only schedulertest children. The instrumented kernel may also
    # emit metrics for unrelated user processes.
    rows = [r for r in all_rows if r["name"] == "schedulertest"]

    print("\nPer-process measurements")
    print("scheduler pid arrival first finish turnaround waiting response")
    for r in rows:
        print(
            f'{r["scheduler"]:8} {r["pid"]:3d} {r["arrival"]:7d} '
            f'{r["first"]:5d} {r["finish"]:6d} {r["turnaround"]:10d} '
            f'{r["waiting"]:7d} {r["response"]:8d}'
        )

    summary = {}
    for sched in ("FIFO", "RR", "MLFQ"):
        rs = [r for r in rows if r["scheduler"] == sched]
        if not rs:
            continue
        summary[sched] = {
            "Average Turnaround": sum(r["turnaround"] for r in rs) / len(rs),
            "Average Waiting": sum(r["waiting"] for r in rs) / len(rs),
            "Average Response": sum(r["response"] for r in rs) / len(rs),
            "Processes": len(rs),
        }

    print("\nAverage scheduler metrics")
    print("| Scheduler | Avg. Turnaround | Avg. Waiting | Avg. Response | N |")
    print("|---|---:|---:|---:|---:|")
    for sched in ("FIFO", "RR", "MLFQ"):
        if sched in summary:
            s = summary[sched]
            print(
                f'| {sched} | {s["Average Turnaround"]:.2f} | '
                f'{s["Average Waiting"]:.2f} | {s["Average Response"]:.2f} | '
                f'{s["Processes"]} |'
            )

    with Path("scheduler_metrics.csv").open("w", newline="") as f:
        w = csv.writer(f)
        w.writerow([
            "scheduler", "pid", "arrival", "first", "finish",
            "turnaround", "waiting", "response"
        ])
        for r in rows:
            w.writerow([
                r["scheduler"], r["pid"], r["arrival"], r["first"],
                r["finish"], r["turnaround"], r["waiting"], r["response"]
            ])

    with Path("scheduler_averages.csv").open("w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["scheduler", "avg_turnaround", "avg_waiting", "avg_response"])
        for sched in ("FIFO", "RR", "MLFQ"):
            if sched in summary:
                s = summary[sched]
                w.writerow([
                    sched,
                    f'{s["Average Turnaround"]:.6f}',
                    f'{s["Average Waiting"]:.6f}',
                    f'{s["Average Response"]:.6f}',
                ])

if __name__ == "__main__":
    main()
