# Git History & Uncommitted Changes

[← Back to Index](index.md)

---

## 1. Committed History (`af0f656` .. `e78c4e0`, 55 commits on `main`)

1. **Initial Simulator & Core TLM Modules (`af0f656` .. `92b857d`)**:
   - SystemC/TLM-2.0 simulator setup, `include/` & `src/` reorganization, `faas_module` inheritance, `source`, `sink`, `server`, `parallel_server`, `fifo`, `fork*`, `merge`, `faas_mm_interface`.
2. **Runtime Distributions, Sync & Trace Scripting (`221fa07` .. `4b1457e`)**:
   - Synchronous `server`, `closed_sys_source`, `on_off` distribution, `.trc` dynamic property playback (`trace`), `faas_distribution_base` centralization, warmup windows, `plotter.py`/`event_plotter.py`.
3. **Windowed Stats, Graphviz & NoCs (`60a1300` .. `21e4c25`)**:
   - `faas::set_tracked_stat`, `VAR`/`STD`, metric transform function, global seed, Graphviz topology visualization (`initialize_graph`, `create_graph`), hierarchical router graphing, `double_ring`, `mesh_2d`, `mvm`/`mvm_multitenant`.
4. **Trace-Driven Architecture Modeling (`268230c` .. `5f0fb2b`)**:
   - `fusion_server`, `replicate`, `source_trace` (`trace_extension`), `max_occupancy` recording in `fifo`.
5. **Pipelining, Pigasus & Flit-Level Simulation (`887eff4` .. `e78c4e0` HEAD)**:
   - `pipelined_server` (`887eff4`), initial Pigasus models (`7082a36`: `pigasus_fifo`, `test_fifo`, `test_overflow`, traces, `fifo_size.py`), and flit-level simulation (`e78c4e0`: `fifo_flit`, `server_flit`, `passthrough`, `fork_overflow`, `pigasus_flit_fifo`, `pigasus_flit_opt`, `overflow_flit_test`).

---

## 2. Uncommitted Changes in Working Tree

### Modified Tracked Files (`28` modified)
- **Build**: [`Makefile`](../Makefile) (removed `-g` from `CFLAGS`), [`pigasus/Makefile`](../pigasus/Makefile) (replaced `pigasus_flit_opt` with 9 new targets), [`pigasus/run.sh`](../pigasus/run.sh) (updated args to `outputs/optimize_server_pt0_10u/mod_sizes_${trace}.csv`).
- **Simulation & Lifecycle**:
  - [`include/faas.h`](../include/faas.h), [`src/faas.cpp`](../src/faas.cpp): Added `windowed_stats = false` to `run_simulation()`, per-window `stats_<i>.json` dumps + `clear_stats()`, early break on `faas_module::are_all_modules_done()`, updated `set_tracked_stat` to add `SUM`.
  - [`include/faas_module.h`](../include/faas_module.h), [`src/faas_module.cpp`](../src/faas_module.cpp): Added `FAAS_STAGE`, `add_stat` template stub, `are_all_modules_done()`.
  - `set_module_done(false/true)` added across [`closed_sys_source.cpp`](../src/closed_sys_source.cpp), [`fifo.cpp`](../src/fifo.cpp), [`fifo_flit.cpp`](../src/fifo_flit.cpp), [`fusion_server.cpp`](../src/fusion_server.cpp), [`parallel_server.cpp`](../src/parallel_server.cpp), [`pipelined_server.cpp`](../src/pipelined_server.cpp), [`replicate.cpp`](../src/replicate.cpp), [`server.cpp`](../src/server.cpp), [`server_flit.cpp`](../src/server_flit.cpp), [`sink.cpp`](../src/sink.cpp), [`source_mm.cpp`](../src/source_mm.cpp).
  - [`src/merge.cpp`](../src/merge.cpp): Whitespace removal.
- **Recorder Refactor**:
  - [`include/recorder.h`](../include/recorder.h), [`src/recorder.cpp`](../src/recorder.cpp), [`src/fork.cpp`](../src/fork.cpp): Added `stat_type::SUM` and `modifier_type::{NONE, GT, LT}`, `add_stat<T, MOD_DATA_T>()`, `record_event<T, MOD_DATA_T>()`, auto-inserted `COUNT`, `SUM` prerequisite for `MEAN`/`VAR`, `"modifier"` + `"NaN"`/`"Inf"` JSON output; removed explicit `COUNT` from caller `add_stats()` calls.
- **Module Behavioral Changes**:
  - [`include/fifo.h`](../include/fifo.h), [`src/fifo.cpp`](../src/fifo.cpp): Added `latency_count_recorder` (`flit_count`), `pkt_time_fifo`, `fifo::add_stat()`, warning+break when `occupancy == 0 && packet_size > fifo_capacity`, and **commented out `full.write(1)` / `full.write(0)`**.
  - [`include/fifo_flit.h`](../include/fifo_flit.h), [`src/fifo_flit.cpp`](../src/fifo_flit.cpp): Added `latency_recorder` (`MAX`, `SUM`, `MEAN`, plus `COUNT` `GT 10E-6*400E6`), switched `time_diff` to `std::lround`, clamped `fifo_capacity` with `std::max`, added `occupancy + incoming_packet_size < outgoing_packet_size` check.
  - [`src/server_flit.cpp`](../src/server_flit.cpp): Deferred `trace_ext` latency to `send_process()` after `b_transport` + `wait(delay)`; deferred freeing `current_transaction` until next arrival.
  - [`include/fusion_server.h`](../include/fusion_server.h), [`src/fusion_server.cpp`](../src/fusion_server.cpp): Added `all_received_events` synchronization so non-final inputs block until all inputs arrive.
  - [`src/source_trace.cpp`](../src/source_trace.cpp): CRLF stripping on CSV header, unknown module downgraded from error to `SC_DEBUG`, `std::round(next.to_seconds())`, local `module_params` in drop loop, `UINT` throughput/drop_rate recorders.
  - [`pigasus/src/pigasus_flit_fifo.cpp`](../pigasus/src/pigasus_flit_fifo.cpp): `nfpm_flit_fifo` capacity set to `-1`; switched to `windowed_stats = true`.
  - `pigasus/out`: Large simulation stdout output log.

### Deleted Tracked Files (`5` deleted)
- `pigasus/src/pigasus_flit_opt.cpp`
- `pigasus/test.csv`
- `pigasus/out_fpm`
- `tests/out`
- `tests/traces/overflow_flit_test.csv` *(breaks `tests/build/overflow_flit_test`)*

### Untracked Files & Directories
- **`pigasus/src/`**: `3d_rendering.cpp`, `paper_example.cpp`, `paper_example_old.cpp`, `pigasus_fccm.cpp`, `pigasus_fccm_flit.cpp`, `pigasus_fifo_opt.cpp`, `pigasus_full.cpp`, `pigasus_server_opt.cpp`, `pigasus_server_opt_pt0.cpp`, `pigasus_server_opt_pt0.cpp.bk`, `rapidd_pt0.cpp`, `type1_pt0.cpp`.
- **`pigasus/scripts/`**: 18 Python sizing/sweep scripts (`optimize_*.py`, `run_pigasus.py`, `extract_fifos_rapidd.py`).
- **`pigasus/plotting/`**: `fifo_latency_time.py`, `fifo_size_time.py`, `plot_percentiles.py`, `plot_percentiles_overload.py`, `plot_percentiles_paper_example.py`, `plot_percentiles_rapidd.py`.
- **`pigasus/traces/`**: `3d_rendering/`, `overload/`, `paper_example/`, `rapidd/`, `type1/`.
- **`pigasus/` misc**: `fifo_sizes.txt`, `mod_sizes.txt`, `outputs.tar.gz`, `outputs_old/`.
