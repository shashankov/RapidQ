#!/usr/bin/env python3
"""Run FAAS unit tests, integration smoke tests, and plotter checks in parallel."""

import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import os
import subprocess
import sys
import tempfile


UNIT_TESTS = [
    ["build/unit_recorder_test"],
    ["build/unit_fifo_trace_test"],
    ["build/unit_routing_server_test"],
]

INTEGRATION_TESTS = [
    ["build/clocked_source_sink"],
    ["build/source_sink"],
    ["build/fifo_test"],
    ["build/fifo_mm_test"],
    ["build/fifo_trace_test"],
    ["build/on_off_test"],
    ["build/nfpm"],
    ["build/fast-slow_path"],
    ["build/bursty_fast-slow_path"],
    ["build/server_test"],
    ["build/pipelined_server_test"],
    ["build/server_trace_test"],
    ["build/closed_system_test"],
    ["build/parallel_server_test"],
    ["build/merge_test", "10"],
    ["build/route_modifier_test"],
    ["build/router_test"],
    ["build/pigasus_arch_simple", "10"],
    ["build/double_ring_test"],
    ["build/mesh_2d_test"],
    ["build/mesh_placement_linear", "10", "0", "1", "2", "3"],
    ["build/fusion_server_test"],
    ["build/replicate_test"],
    ["build/mvm", "mvm_test_run", "1"],
    ["build/mvm_multitenant", "mvm_mt_run", "1"],
    ["build/overflow_trace_test"],
    ["build/overflow_flit_test"],
]

USAGE_GUARD_TESTS = [
    ["build/mvm"],
    ["build/mvm_multitenant"],
    ["build/mesh_placement_linear"],
]


def run_cmd(cmd, env, expected_rc=0, timeout=20):
    try:
        proc = subprocess.run(
            cmd,
            input="0\n",
            text=True,
            capture_output=True,
            env=env,
            timeout=timeout,
        )
    except subprocess.TimeoutExpired:
        return False, f"FAIL: {' '.join(cmd)} timed out after {timeout}s"

    if proc.returncode != expected_rc:
        details = "\n".join(x for x in (proc.stdout[-600:], proc.stderr[-600:]) if x)
        return False, f"FAIL: {' '.join(cmd)} (expected rc={expected_rc}, got {proc.returncode})\n{details}"
    if "W545" in proc.stdout or "W545" in proc.stderr:
        return False, f"FAIL: {' '.join(cmd)} emitted W545 sc_stop warning"
    return True, f"PASS: {' '.join(cmd)}"


def run_plotter_checks(env):
    with tempfile.TemporaryDirectory() as tmpdir:
        dat_a = os.path.join(tmpdir, "a.dat")
        dat_b = os.path.join(tmpdir, "b.dat")
        with open(dat_a, "w") as f:
            f.write("0.0,1.0\n1.0,2.0\n2.0,3.0\n")
        with open(dat_b, "w") as f:
            f.write("0.0,10.0\n1.0,20.0\n2.0,30.0\n")

        out_plot = os.path.join(tmpdir, "plot.png")
        out_ev = os.path.join(tmpdir, "events.png")

        ok1, msg1 = run_cmd(
            ["python3", "../src/plot_scripts/plotter.py", out_plot, dat_a, "throughput", "modA", dat_b, "occupancy", "modB"],
            env,
        )
        ok2, msg2 = run_cmd(
            ["python3", "../src/plot_scripts/event_plotter.py", out_ev, dat_a, "modA", dat_b, "modB"],
            env,
        )
        ok = ok1 and ok2 and os.path.exists(out_plot) and os.path.exists(out_ev)
        if not ok:
            return False, f"FAIL: plotter checks\n{msg1}\n{msg2}"
        return True, "PASS: plotter.py & event_plotter.py"


def parse_args():
    parser = argparse.ArgumentParser(description="Run FAAS test suite")
    parser.add_argument(
        "--group",
        nargs="+",
        choices=["unit", "integration", "usage", "plotter", "all"],
        default=["all"],
        help="Test groups to execute (default: all)",
    )
    parser.add_argument(
        "--shard",
        default="1/1",
        help="Shard specification i/N (1-indexed) for splitting selected tests across CI jobs",
    )
    args = parser.parse_args()
    idx_str, total_str = args.shard.split("/")
    shard_idx, shard_total = int(idx_str), int(total_str)
    if shard_total < 1 or shard_idx < 1 or shard_idx > shard_total:
        parser.error(f"Invalid --shard '{args.shard}'; expected i/N with 1 <= i <= N")
    groups = {"unit", "integration", "usage", "plotter"} if "all" in args.group else set(args.group)
    return groups, shard_idx, shard_total


def main():
    groups, shard_idx, shard_total = parse_args()
    tests_dir = os.path.dirname(os.path.abspath(__file__))
    os.chdir(tests_dir)

    env = os.environ.copy()
    env["MPLBACKEND"] = "Agg"

    all_items = []
    if "unit" in groups:
        for cmd in UNIT_TESTS:
            all_items.append(("Unit", cmd, 0))
    if "integration" in groups:
        for cmd in INTEGRATION_TESTS:
            all_items.append(("Integration", cmd, 0))
    if "usage" in groups:
        for cmd in USAGE_GUARD_TESTS:
            all_items.append(("Usage", cmd, 1))
    if "plotter" in groups:
        all_items.append(("Plotter", ["plotter.py & event_plotter.py"], None))

    selected = [item for idx, item in enumerate(all_items) if (idx % shard_total) == (shard_idx - 1)]
    if not selected:
        print(f"Summary: 0/0 passed (empty shard {shard_idx}/{shard_total})")
        return 0

    failures = 0
    total = len(selected)
    workers = min(total, os.cpu_count() or 4)

    with ThreadPoolExecutor(max_workers=workers) as pool:
        future_map = {}
        for group, cmd, expected_rc in selected:
            if group == "Plotter":
                fut = pool.submit(run_plotter_checks, env)
            else:
                fut = pool.submit(run_cmd, cmd, env, expected_rc)
            future_map[fut] = (group, cmd)

        results = []
        for fut in as_completed(future_map):
            group, _ = future_map[fut]
            ok, msg = fut.result()
            results.append((group, ok, msg))
            if not ok:
                failures += 1

    for group, ok, msg in sorted(results, key=lambda r: (r[0], r[2])):
        print(f"[{group}] {msg}")

    print(f"\nSummary: {total - failures}/{total} passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
