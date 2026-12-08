# Known Issues & Fixes Needed

[← Back to Index](index.md)

Prioritized inventory of bugs, broken assets, inconsistencies, and warnings observed during build/test runs and code inspection.

---

**Status:** Items 1–16 below were resolved and verified (with the sole note that unused draft [`pigasus/src/pigasus_full.cpp`](../pigasus/src/pigasus_full.cpp) remains unbuilt by `pigasus/Makefile`).

## P0 — Build, Link & Broken Tests (Resolved)

1. **SystemC Linker Mismatch ([`tests/Makefile`](../tests/Makefile), [`pigasus/Makefile`](../pigasus/Makefile)) — FIXED**
   - Added `-L/usr/local/lib` to `LDFLAGS` and ordered `-lfaas` before `-lsystemc` in `LDLIBS`.
2. **Deleted Test Trace (`tests/traces/overflow_flit_test.csv`) — FIXED**
   - Restored `tests/traces/overflow_flit_test.csv` from `HEAD` and updated [`tests/src/overflow_flit_test.cpp`](../tests/src/overflow_flit_test.cpp) to write to `./outputs/overflow_flit_out` and `overflow_flit_test`.
3. **Broken `nfpm` Trace ([`tests/traces/src.trc:1`](../tests/traces/src.trc#L1)) — FIXED**
   - Updated line 1 to `setmod top.initiator`.
4. **Unvalidated `argv` Accesses — FIXED**
   - Added `argc < 2` usage guards to [`tests/src/mvm.cpp`](../tests/src/mvm.cpp) and [`tests/src/mvm_multitenant.cpp`](../tests/src/mvm_multitenant.cpp).
   - Guarded optional `argv[3]` in [`pigasus/src/paper_example.cpp`](../pigasus/src/paper_example.cpp) and fixed `argc < 3` + optional `latency_cutoff` in [`pigasus/src/paper_example_old.cpp`](../pigasus/src/paper_example_old.cpp).

---

## P1 — Core Simulator Correctness & Memory Bugs (Resolved)

5. **`fifo::full` Backpressure Disabled ([`src/fifo.cpp`](../src/fifo.cpp)) — FIXED**
   - Restored `full.write(1)` (independent of `pkt_fifo.size() == 1`) and `full.write(0)`.
6. **Unsigned Underflow in `fifo` & `fifo_flit` ([`src/fifo.cpp`](../src/fifo.cpp), [`src/fifo_flit.cpp`](../src/fifo_flit.cpp)) — FIXED**
   - Guarded `almost_full_threshold` subtraction against `fifo_capacity < almost_full_offset` in both modules.
7. **`fifo_flit` Timestamp Rounding & Hardcoded Constant ([`src/fifo_flit.cpp`](../src/fifo_flit.cpp), [`include/fifo_flit.h`](../include/fifo_flit.h)) — FIXED**
   - Switched `time_diff` back to `std::floor` with `sc_time_stamp() > last_updated_time` guard; computed `occupancy_area` using pre-update `occupancy` and `prev_area_time`; removed hardcoded `4000s` `GT` stat and added `fifo_flit::add_stat()`.
8. **`source_trace` Rounding, Truncation & EOF Bug ([`src/source_trace.cpp`](../src/source_trace.cpp), [`include/source_trace.h`](../include/source_trace.h)) — FIXED**
   - Removed `std::round(next.to_seconds())`; changed `parse_line()` to return `bool` and read before packet creation to eliminate trailing EOF phantom packets; switched `throughput_recorder` and `drop_rate_recorder` to `data_type::DOUBLE` without `(uint64_t)` truncation.
9. **`faas_mm_interface::free()` Stale Extensions ([`src/faas_module.cpp`](../src/faas_module.cpp)) — FIXED**
   - Clears `faas_extension`, `trace_extension::params`, and `routing_extension::routes` before `trans->reset()`.
10. **`recorder` Type-Punning, Modifiers, `MIN` & Windowing ([`include/recorder.h`](../include/recorder.h), [`src/recorder.cpp`](../src/recorder.cpp), [`src/faas.cpp`](../src/faas.cpp)) — FIXED**
    - Made `data_type::UINT` and `COUNT` consistently `uint64_t`, added type-safe `value_to_double` / `value_to_sc_time` / `allocate_for_dtype` helpers, and aligned `fifo` and `source_trace` types.
    - Implemented `stat_type::MIN` across `add_stat`, `record_event`, `get_stat`, `validate_stats`, and `clear_stats`.
    - Keyed stats by `(stat_type, modifier_type, param)` so multiple `GT`/`LT` thresholds coexist; auto-added `{COUNT, mod, param}` and `{SUM, mod, param}` / `{VAR, mod, param}`; divided filtered `MEAN`/`VAR` by `COUNT(mod, param)`.
    - Updated `reset_data(..., TAVG)` to reset `tavg->time` and `get_stat(TIME_AVERAGE)` to integrate trailing duration regardless of `count`.
    - Moved `windowed_stats` `clear_stats()` to start of subsequent windows so final `stats.json` is preserved; erased `this` in `~recorder()`; guarded empty `recorder_map` `pop_back()` in `faas::print_stats`; fixed `validate_stats()` fallthrough and called it in `get_stats()`.
11. **`router` `module_map` Index Swap ([`include/faas_module.h`](../include/faas_module.h), [`src/faas_module.cpp`](../src/faas_module.cpp), [`src/noc_utils/router.cpp`](../src/noc_utils/router.cpp)) — FIXED**
    - Pre-sized `module_map` in `faas_module::faas_module()` and switched all modules to `set_module_type()` indexed by `module_id`.
12. **Server & Sink Bugs — FIXED**
    - [`src/server_flit.cpp`](../src/server_flit.cpp): Fixed `utilization_recorder` interval (`[sc_time_stamp(), next_free_time]`), combined `while (transaction_in_progress || sc_time_stamp() < next_free_time)` loop.
    - [`src/pipelined_server.cpp`](../src/pipelined_server.cpp): Recorded `utilization` (`0`), `backpressure`, and `throughput`; removed redundant `COUNT`; reset `delay = SC_ZERO_TIME` per transaction.
    - [`src/sink.cpp`](../src/sink.cpp): Recorded `throughput_recorder`, removed duplicate `utilization_recorder` event, freed `latency_recorders` in `~sink()`.
    - [`src/fusion_server.cpp`](../src/fusion_server.cpp): Used `while` on `fuse_count_remaining[socket_id] == 0` and `set_auto_extension(ext->clone())`.
    - [`src/replicate.cpp`](../src/replicate.cpp), [`include/replicate.h`](../include/replicate.h): Used per-socket `out_delay`, zero-initialized `total_packets_sent`, added `~replicate()`.
    - [`src/parallel_server.cpp`](../src/parallel_server.cpp): Reset `delay = SC_ZERO_TIME` in `packet_received` and per transaction in `send_process`.
13. **Uninitialized Pointers, `delete` Mismatches & `property`/`trace`/`distribution` Bugs — FIXED**
    - Replaced `delete` with `delete[]` for `get_data_ptr()` allocations across core modules.
    - Initialized pointers/members and added cleanup destructors in `clocked_source`, `clocked_sink`, `stochastic_route_modifier`, `fork_dd`, `fork_burst`, `trace`, and `faas_sockets.h`.
    - Fixed `property::set()` to log `this->value` before updating; fixed `trace.cpp` `END` (`line_number = return_line`), CSV `substr(oldpos, pos - oldpos)`, and `strtok_r` `nullptr` checks; initialized `faas_on_off` default constructor and `set_param()`.

---

## P2 — Pigasus Models, Scripts, Plotting & Warnings (Resolved)

14. **Pigasus C++ Issues (`pigasus/src/*.cpp`) — FIXED**
    - Replaced `while (!file.eof())` with `while (file >> val)` and added length validation across all 10 `pigasus/src/*.cpp` models.
    - Fixed destructor leaks in `rapidd_pt0.cpp` and `type1_pt0.cpp`, and separated `nfpm_fingerprint_fifo->full` onto `fifo_full[2]` in `rapidd_pt0.cpp`.
    - Fixed `pigasus_flit_fifo.cpp` `pg2nfpm_fork->blocked_sockets[1]` binding (`pg_fork_blocked[1]`) and initialized fork blocked signals.
    - Added `set_module_type(FAAS_STAGE)` and `set_module_done(true)` in `pigasus_server_opt.cpp` and `pigasus_fifo_opt.cpp`.
    - *(Note: unused draft `pigasus_full.cpp` is not part of `pigasus/Makefile` and remains unbuilt.)*
15. **Broken Scripts & Plotters — FIXED**
    - Updated `optimize_overload_pt0.1*.py` to invoke `build/rapidd_pt0` and read `outputs/rapidd_opt/`, and `extract_fifos_rapidd.py` to read `traces/overload/`.
    - Updated `optimize_paper_example_pt0.1.py` to invoke `build/paper_example_old` (added to `pigasus/Makefile`).
    - Fixed `MAX_SIZES` and `mod_sizes_old` length (`14`) in `optimize_rapidd_pt0.1_onestage.py` and `optimize_overload_pt0.1_onestage.py`.
    - Fixed `optimize_server_pt0.py` to pass `str(THRESHOLD)` and read `outputs/pigasus_server_opt/<trace>_<us>/stats.json`.
    - Updated `pigasus/run.sh` with usage check and `outputs_old/optimize_server_pt0_10u` fallback.
    - Updated `pigasus/plotting/fifo_latency_time.py` to match `'flit_count'` as well as `'latency'`.
    - Added `resolve_plot_script()` in `src/faas.cpp` (with `FAAS_PLOT_SCRIPTS_DIR`), fixed `plotter.py` (`sep=','`, `.title()` comparison), and fixed `event_plotter.py` (`ax[i // 2][0]`).
16. **Compiler Warnings & Double `sc_stop()` — FIXED**
    - Handled all `faas_module::type` enum values and fixed `-Wwrite-strings` in `src/faas_module.cpp` and `src/faas.cpp` (zero warnings with `-Wall`).
    - Checked `sc_core::sc_get_status() != sc_core::SC_STOPPED` before `sc_core::sc_stop()` in `src/faas.cpp` (eliminating `W545`).
