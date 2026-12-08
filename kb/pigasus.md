# Pigasus & Architecture Case Studies (`pigasus/`)

[← Back to Index](index.md)

The [`pigasus/`](../pigasus) directory contains application-specific SystemC topologies, trace datasets, Python DSE (design-space exploration) sizing optimizers, and plotting scripts used in the **RapidQ** paper (see [rapidq-paper.md](rapidq-paper.md) for the paper's modeling & tuning formulation).

---

## 1. C++ Simulation Models (`pigasus/src/`)

Most multi-stage models define a local `stage : public faas_module` wrapper with `sc_vector<faas_initiator_socket<>> initiators`, `sc_vector<faas_target_socket<>> targets`, `full` signals, and `full_in` pointers.

### Built by `pigasus/Makefile` (`12` targets)
| Target | Source | Pipeline / Purpose |
| :--- | :--- | :--- |
| `pigasus_fifo` | [pigasus_fifo.cpp](../pigasus/src/pigasus_fifo.cpp) | Early `fifo` + `server` Pigasus IDS model (`fpm_flit`, `fpm_rule` 8-lane `replicate`/`fusion_server`, `pg`, `nfpm`, `cpu`). |
| `test_fifo` | [test_fifo.cpp](../pigasus/src/test_fifo.cpp) | Minimal `source_trace -> fifo -> server -> sink` sanity test. |
| `pigasus_flit_fifo` | [pigasus_flit_fifo.cpp](../pigasus/src/pigasus_flit_fifo.cpp) | Flit-level Pigasus IDS (`fifo_flit` + `server_flit`) with `windowed_stats = true`. |
| `pigasus_fifo_opt` | [pigasus_fifo_opt.cpp](../pigasus/src/pigasus_fifo_opt.cpp) | 6-stage `fifo_flit` + `server_flit` Pigasus reading 13 FIFO capacities from `<fifo_sizes_file>` (`<trace> <num_stages> <fifo_sizes_file>`). |
| `pigasus_server_opt` | [pigasus_server_opt.cpp](../pigasus/src/pigasus_server_opt.cpp) | 6-stage `fifo_flit` + `server_flit` Pigasus parameterized by 12 `mod_sizes` and `<latency_cutoff>` *(note: `fifo_flit` lacks `add_stat()`, so cutoff is unused)*. |
| `pigasus_server_opt_pt0` | [pigasus_server_opt_pt0.cpp](../pigasus/src/pigasus_server_opt_pt0.cpp) | 5-stage `fifo` (infinite capacity) + `server_flit` Pigasus using `fifo::add_stat("latency", SUM, GT, latency_cutoff*400E6)` for tail-latency module sizing. |
| `pigasus_fccm` | [pigasus_fccm.cpp](../pigasus/src/pigasus_fccm.cpp) | 5-stage FCCM Pigasus using `fifo` + `server_flit`, accepting `<trace> <num_stages> <mod_sizes_file> [fifo_sizes_file]` (12 `mod_sizes`, 8 `fifo_sizes`; `floor` on `sm_widerules`). |
| `pigasus_fccm_flit` | [pigasus_fccm_flit.cpp](../pigasus/src/pigasus_fccm_flit.cpp) | Flit-level FCCM Pigasus (`fifo_flit` for FPGA stages, `fifo` for `cpu_fifo`, `ceil` on `sm_widerules`). |
| `rapidd_pt0` | [rapidd_pt0.cpp](../pigasus/src/rapidd_pt0.cpp) | 6-stage `fifo` + `server_flit` RAPIDD FPM+NFPM pipeline (`fpm_flit`, `fpm_rule`, `fpm_downshift`, `fpm_helper`, `fpm_join`, `nfpm`) with 14 `mod_sizes` and closed playback (`is_open_system = false`). |
| `type1_pt0` | [type1_pt0.cpp](../pigasus/src/type1_pt0.cpp) | 5-stage `fifo` + `server_flit` FPM-only pipeline (`fpm_flit`..`fpm_join`, 12 `mod_sizes`, 4-rule/flit compaction) for `traces/type1/trace.csv`. |
| `paper_example` | [paper_example.cpp](../pigasus/src/paper_example.cpp) | Single-stage `initiator -> fifo_flit -> server_flit -> sink` open-system model (`<trace> <mod_sizes_file> [fifo_sizes_file]`). |
| `3d_rendering` | [3d_rendering.cpp](../pigasus/src/3d_rendering.cpp) | 2-stage `raster_fifo -> raster_server -> zculling_fifo -> zculling_server -> sink` using `fifo_flit` + `server_flit`, `mod_sizes[0]` unroll factor, and `zculling_fifo_size`. |

### Additional Files Not in `pigasus/Makefile`
- [`pigasus/src/test_overflow.cpp`](../pigasus/src/test_overflow.cpp): `fork_overflow` unit harness.
- [`pigasus/src/paper_example_old.cpp`](../pigasus/src/paper_example_old.cpp): Earlier `fifo`-based closed-system `paper_example` with `latency_cutoff` `SUM`/`GT` stat.
- [`pigasus/src/pigasus_full.cpp`](../pigasus/src/pigasus_full.cpp): Older unfinished flat Pigasus model with an empty `int main() {}`.
- `pigasus/src/pigasus_server_opt_pt0.cpp.bk`: Backup copy.

---

## 2. Python DSE & Runner Scripts (`pigasus/scripts/`, `pigasus/run.sh`)

- **Pigasus sizing**:
  - `optimize_pigasus.py`: Binary-searches 12 `mod_sizes` for `build/pigasus_fccm` or `build/pigasus_fccm_flit` (`FLIT = "_flit"`) across 7 traces (`mixed-1`..`5`, `normal-7`, `normal-12`).
  - `run_pigasus.py`: Runs fixed `mod_sizes` + `fifo_sizes` on `build/pigasus_fccm_flit` across all 7 traces and extracts `drop_rate` + per-FIFO `max_occupancy`.
  - `optimize_fifo.py`: Binary-searches 13 FIFO sizes for zero drops with `build/pigasus_fifo_opt`.
  - `optimize_server.py`, `optimize_server_pt0.py`, `optimize_server_pt0.1.py`, `optimize_server_pt0.1_onestage.py`: Sweeps `mod_sizes` across latency cutoffs and percentiles (`100..50`).
- **RAPIDD / Overload / Type1**:
  - `optimize_rapidd_pt0.1.py`, `optimize_rapidd_pt0.1_onestage.py`, `extract_fifos_rapidd.py`
  - `optimize_overload_pt0.1.py`, `optimize_overload_pt0.1_onestage.py` *(targets nonexistent `build/overload_pt0`)*
  - `optimize_type1_pt0.1.py`
- **Paper Example & 3D Rendering**:
  - `optimize_paper_example.py`, `optimize_paper_example_pt0.1.py`
  - `optimize_3d.py`, `optimize_3d_old.py` (sweeps unroll factor and `zculling_fifo` size for `TARGET = 144` FPS)
- **Batch script**: [`pigasus/run.sh`](../pigasus/run.sh)

---

## 3. Plotting & Traces (`pigasus/plotting/`, `pigasus/traces/`)

- **Plotting scripts**:
  - [`pigasus/plotting/fifo_size.py`](../pigasus/plotting/fifo_size.py): Plots `.dat` FIFO occupancy vs. time.
  - `fifo_size_time.py`, `fifo_latency_time.py`: Plots windowed `stats_<i>.json` max FIFO occupancy and max latency over simulation windows.
  - `plot_percentiles.py`, `plot_percentiles_overload.py`, `plot_percentiles_paper_example.py`, `plot_percentiles_rapidd.py`: Stacked bar charts of throughput vs. latency cutoff and percentile (`50%..100%`).
- **Trace datasets (`pigasus/traces/`)**:
  - Root Pigasus packet traces: `mixed-1.csv`..`mixed-5.csv`, `normal-7.csv`, `normal-12.csv` (and `old/`).
  - `3d_rendering/`: `input_trace_faas_trace.csv`, `mixed_*.csv`, `small_*.csv`, and `gen_mix.py`.
  - `paper_example/`: `1.csv`, `1_half.csv`, `10.csv`, and `gen_trace.py`.
  - `rapidd/`, `overload/`, `type1/`: E5 CADETS and rule traces.
