# FPGA-as-a-System Simulator (FAAS) / RapidQ

A SystemC / TLM-2.0 discrete-event queueing simulator for modeling FPGA architectures, input-dependent streaming pipelines, and Networks-on-Chip (NoCs), with built-in statistics collection, trace-driven execution, and Graphviz visualization.

This repository hosts the simulator and case-study models for **RapidQ** (*"RapidQ: Queueing-based Performance Modeling Framework for Rapid Simulation and Automated Tuning of Input-Dependent Streaming FPGA Pipelines"*, IISWC 2026). RapidQ models streaming HLS pipelines as queueing systems driven by one-shot functional workload traces (`source_trace`), enabling rapid co-tuning of buffer depths and kernel throughputs/unroll factors (>7× faster than cycle-accurate HLS simulators, >100× faster than RTL simulation, and up to 42% resource savings).

Tested with **SystemC 2.3.3**.

> For a detailed, topic-indexed guide to the architecture, RapidQ paper mapping, module catalog, build/test matrix, git state, and known issues, see the local Knowledge Base at [`kb/index.md`](kb/index.md).

## Prerequisites

- **SystemC 2.3.3** (headers & `libsystemc`)
- **Graphviz** development libraries (`libcgraph`, `libgvc`) for architecture graph generation
- **g++** and **make**
- **Python 3** (used by `faas::print_stats` via `python3 -m json.tool`, plus `matplotlib`, `pandas`, and `numpy` for plotting and optimization scripts)

## Repository Structure

- `kb/`: Local hierarchical Knowledge Base (start at [`kb/index.md`](kb/index.md))
- `include/`, `src/`: Core simulator library (`lib/libfaas.a`)
  - `include/distribution/`, `src/distribution/`: Inter-arrival and service-time distributions (`constant`, `exponential`, `on_off`)
  - `include/noc_utils/`, `src/noc_utils/`: `crossbar`, `routing_table`, `router`, `double_ring`, and `mesh_2d`
  - `src/plot_scripts/`: `plotter.py` and `event_plotter.py`
- `tests/`: Unit and integration tests (`tests/src/`), trace inputs (`tests/traces/`), and simulation outputs (`tests/outputs/`)
- `pigasus/`: Pigasus IDS and accelerator architecture models (`pigasus/src/`), sizing/sweep scripts (`pigasus/scripts/`), plotting scripts (`pigasus/plotting/`), and trace datasets (`pigasus/traces/`)

## Building the Library

Run `make` in the top-level directory to build `lib/libfaas.a`:

```bash
make
```

Clean build artifacts with:

```bash
make clean
```

## Building and Running Tests

Build all 27 test targets from `tests/`:

```bash
cd tests
make all
```

Or build a specific test:

```bash
make build/<test_name>
```

> **Note (Dual SystemC Installations):** If your system has both `/usr/local/include/systemc` (e.g., C++14 ABI) and `/usr/lib/x86_64-linux-gnu/libsystemc.so` (e.g., C++17 ABI), the linker may pick the wrong `libsystemc.so` and fail with `undefined reference to sc_core::sc_api_version_2_3_3_cxx201402L...`. Pass `-L/usr/local/lib` explicitly:
>
> ```bash
> make LDFLAGS="-I../include -L../lib -L/usr/local/lib" all
> ```

### Running Tests

Executables are placed in `tests/build/` and expect to be run from the `tests/` directory (because trace paths like `traces/...` and output paths like `./outputs/...` are relative to `tests/`):

```bash
cd tests
build/<test_name>
```

Several tests take command-line arguments:
- `build/merge_test <sim_seconds>` and `build/pigasus_arch_simple <sim_seconds>` (default runs are unbounded or very long)
- `build/mesh_placement_linear <sim_seconds> <pos0> <pos1> <pos2> <pos3>`
- `build/mvm <output_subdir> <sim_seconds> [placement_file]`
- `build/mvm_multitenant <output_subdir> <sim_seconds> [placement_file]`

> **Currently Broken Tests (known issues in working tree):**
> - `build/overflow_flit_test`: `tests/traces/overflow_flit_test.csv` is deleted in the working tree (`tests/traces/overflow_flit_test.bk.csv` exists).
> - `build/nfpm`: `tests/traces/src.trc` references `initiator` instead of `top.initiator`.

## Building and Running Pigasus Models

From `pigasus/`:

```bash
cd pigasus
make all
# Or if SystemC ABI mismatch occurs:
make LDFLAGS="-I../include -L../lib -L/usr/local/lib" all
```

Binaries are placed in `pigasus/build/` (e.g., `pigasus_fifo`, `pigasus_flit_fifo`, `pigasus_server_opt`, `pigasus_server_opt_pt0`, `pigasus_fifo_opt`, `pigasus_fccm`, `pigasus_fccm_flit`, `rapidd_pt0`, `type1_pt0`, `paper_example`, `3d_rendering`, `test_fifo`). Run them from `pigasus/` with their expected trace/config arguments (invoke a binary without arguments to print its usage line).

## Core Modules Overview

- **Sources & Sinks**: `source`, `source_mm`, `source_trace` (CSV-driven per-packet parameters via `trace_extension`), `closed_sys_source`, `clocked_source`, `sink`, `clocked_sink`, `dummy_source`, `dummy_sink`
- **Queues & Processing**: `fifo`, `fifo_flit`, `server`, `server_flit`, `pipelined_server`, `parallel_server`, `fusion_server`
- **Routing & Topology**: `fork`, `fork_overflow`, `fork_rr`, `fork_dd`, `fork_burst`, `merge`, `replicate`, `passthrough`, `socket_monitor`, `route_modifier`, `route_modifier_rr`, `stochastic_route_modifier`
- **NoC**: `crossbar`, `routing_table`, `router`, `double_ring`, `mesh_2d`
- **Simulation & Instrumentation**: `faas` (`run_simulation`, `run_simulation_interactive`, `print_stats`, `initialize_graph`, `create_graph`, `set_tracked_stat`), `recorder` (`SUM`, `MEAN`, `TIME_AVERAGE`, `MAX`, `VAR`, `STD`, `COUNT`, `THROUGHPUT` with `NONE`/`GT`/`LT` modifiers), `trace` (`.trc` runtime property updates)

## Outputs & Visualization

- Simulations write `stats.json` and `stats.pretty.json` (plus `warmup_stats.json` / `stats_<i>.json` when warmup or `windowed_stats` is enabled) and per-metric `.dat` files into the configured output directory.
- Graphviz topology graphs (`<name>.svg`) are generated when `faas::initialize_graph(...)` and `faas::create_graph()` are called.

## Citation

If you use this simulator or the RapidQ modeling framework in your research, please cite:

<details>
<summary>BibTeX</summary>

```bibtex
@inproceedings{obla2026rapidq,
  author    = {Obla, Shashank and Li, Bin and Hoe, James C.},
  title     = {{RapidQ}: Queueing-based Performance Modeling Framework for Rapid Simulation and Automated Tuning of Input-Dependent Streaming {FPGA} Pipelines},
  booktitle = {2026 IEEE International Symposium on Workload Characterization (IISWC)},
  year      = {2026},
  pages     = {663--674},
  doi       = {10.1109/IISWC71020.2026.00063}
}
```

</details>
