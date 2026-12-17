#!/usr/bin/env python3
"""Find the first sensor fault in a simulator log and reproduce it.

Steps:
  1. Read the CSV log written by train_sim.
  2. Find the first tick where any block's sensor reads FAULT.
  3. Check the fail-safe rule: the signal protecting that block must be RED.
  4. Re-run the simulator with the same config, stopping at that tick
     (train_sim --until <tick>), and compare the new log row by row with the
     original up to that tick. Identical rows mean the fault reproduces.
  5. Print the track as it looked at the fault tick.

Usage:
  python3 scripts/replay_fault.py --log fault_run.csv --config config/fault_demo.cfg
  (add --sim path/to/train_sim if the program is not at build/train_sim)

Exit code: 0 if the fault reproduces and the signal was RED (or the log has
no fault), 1 otherwise.
"""

import argparse
import csv
import subprocess
import sys
import tempfile
from pathlib import Path


def read_log(path):
    """Return the log as a list of dicts, with tick and block as ints."""
    with open(path, newline="") as f:
        rows = list(csv.DictReader(f))
    for row in rows:
        row["tick"] = int(row["tick"])
        row["block"] = int(row["block"])
    return rows


def find_first_fault(rows):
    """Return the first row whose sensor reads FAULT, or None."""
    for row in rows:
        if row["sensor"] == "FAULT":
            return row
    return None


def render_tick(rows, tick):
    """Rebuild the one-line track picture for one tick from the log."""
    cells = []
    for row in sorted((r for r in rows if r["tick"] == tick), key=lambda r: r["block"]):
        label = row["train"]
        if row["sensor"] == "FAULT":
            label += "!" if label else "!!"
        cells.append(f"{row['signal'][0]}[{label.center(4)}]")
    return " ".join(cells)


def replay(sim_path, config_path, until_tick):
    """Run the simulator up to until_tick and return the rows of its log."""
    with tempfile.TemporaryDirectory() as tmp:
        log_path = Path(tmp) / "replay.csv"
        result = subprocess.run(
            [str(sim_path), str(config_path), "--log", str(log_path),
             "--until", str(until_tick), "--quiet"],
            capture_output=True, text=True,
        )
        if result.returncode not in (0, 2):  # 2 = ran, but found a safety violation
            sys.exit(f"Simulator failed to run:\n{result.stderr}")
        return read_log(log_path)


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--log", required=True, help="CSV log from train_sim")
    parser.add_argument("--config", required=True, help="config file used for that run")
    parser.add_argument("--sim", default="build/train_sim", help="path to train_sim")
    args = parser.parse_args()

    original = read_log(args.log)
    fault = find_first_fault(original)
    if fault is None:
        print("No sensor fault found in the log. Nothing to replay.")
        return 0

    tick, block = fault["tick"], fault["block"]
    print(f"First fault: sensor on block {block} reads FAULT at tick {tick}.")

    # Fail-safe check: a failed sensor must make its signal RED.
    fail_safe_ok = fault["signal"] == "RED"
    print(f"Signal S{block} at that tick: {fault['signal']} -> "
          f"{'fail-safe OK' if fail_safe_ok else 'FAIL-SAFE BROKEN'}")

    # Replay the run up to the fault and compare.
    replayed = replay(args.sim, args.config, tick)
    expected = [r for r in original if r["tick"] <= tick]
    mismatch = next((i for i, (a, b) in enumerate(zip(expected, replayed)) if a != b), None)

    if mismatch is None and len(expected) == len(replayed):
        print(f"Replay matches the original log: {len(expected)} rows identical "
              f"up to tick {tick}. Fault reproduced.")
        reproduced = True
    else:
        print("Replay does NOT match the original log.")
        if mismatch is not None:
            print(f"  original: {expected[mismatch]}")
            print(f"  replay:   {replayed[mismatch]}")
        else:
            print(f"  original has {len(expected)} rows, replay has {len(replayed)}")
        reproduced = False

    print(f"\nTrack at tick {tick - 1} (before the fault):")
    print("  " + render_tick(original, tick - 1))
    print(f"Track at tick {tick} (fault):")
    print("  " + render_tick(original, tick))

    return 0 if (reproduced and fail_safe_ok) else 1


if __name__ == "__main__":
    sys.exit(main())
