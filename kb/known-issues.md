# Known Issues & Fixes Needed

[← Back to Index](index.md)

Prioritized inventory of bugs, broken assets, inconsistencies, and warnings observed during build/test runs and code inspection.

---

## P0 — Build, Link & Broken Tests

1. **SystemC Linker Mismatch ([`tests/Makefile`](../tests/Makefile), [`pigasus/Makefile`](../pigasus/Makefile))**
   - `LDFLAGS=-I../include -L../lib` omits `-L/usr/local/lib`, causing `ld` to link `/usr/lib/x86_64-linux-gnu/libsystemc.so` (C++17 ABI) against objects compiled with `/usr/local/include/systemc` (C++14 ABI). Also `LDLIBS` puts `-lsystemc` before `-lfaas`.
2. **Deleted Test Trace (`tests/traces/overflow_flit_test.csv`)**
   - `tests/Makefile:86` builds `overflow_flit_test` and [`tests/src/overflow_flit_test.cpp:38`](../tests/src/overflow_flit_test.cpp#L38) opens `"traces/overflow_flit_test.csv"`, failing at runtime (`Trace file not found`). `overflow_flit_test.bk.csv` still exists. Also line `72` collides with `outputs/overflow_trace_out`.
3. **Broken `nfpm` Trace ([`tests/traces/src.trc:1`](../tests/traces/src.trc#L1))**
   - Uses `setmod initiator` instead of `setmod top.initiator`, failing `nfpm` with `Module name: initiator not found`.
4. **Unvalidated `argv` Accesses**
   - [`tests/src/mvm.cpp:486`](../tests/src/mvm.cpp#L486) and [`tests/src/mvm_multitenant.cpp:558`](../tests/src/mvm_multitenant.cpp#L558) crash on `std::string(argv[1])` when `argc < 2`.
   - [`pigasus/src/paper_example.cpp:91,113`](../pigasus/src/paper_example.cpp#L91-L113) checks `argc < 3` but passes `argv[3]` (`nullptr` -> crash if omitted).
   - [`pigasus/src/paper_example_old.cpp:76,94,98`](../pigasus/src/paper_example_old.cpp#L76-L98) checks `argc < 2` but reads `argv[2]` and `argv[3]`.

---

## P1 — Core Simulator Correctness & Memory Bugs

5. **`fifo::full` Backpressure Disabled ([`src/fifo.cpp:62, 123`](../src/fifo.cpp#L60-L63))**
   - `full.write(1)` and `full.write(0)` are commented out, leaving `fifo::full` permanently `0` and disabling backpressure for `fork_overflow`, `fork_rr`, and `replicate`.
6. **Unsigned Underflow in `fifo` & `fifo_flit` ([`src/fifo.cpp:170`](../src/fifo.cpp#L170), [`src/fifo_flit.cpp:210, 214`](../src/fifo_flit.cpp#L210-L214))**
   - `almost_full_threshold(fifo_capacity - almost_full_offset)` wraps to `~UINT64_MAX` if `fifo_capacity < almost_full_offset` (even in `fifo_flit` where `fifo_capacity` member is clamped via `std::max` on line `210`, line `214` still subtracts the unclamped parameter).
7. **`fifo_flit` Timestamp Rounding & Hardcoded Constant ([`src/fifo_flit.cpp:6, 26, 29, 233`](../src/fifo_flit.cpp#L6-L29))**
   - `std::lround` + `last_updated_time += sc_time::from_seconds(time_diff)` can advance `last_updated_time` past `sc_time_stamp()`, causing negative time delta -> `uint64_t` wraparound on the next update.
   - `occupancy_area` uses post-update `occupancy` instead of pre-update `occupancy`.
   - Constructor line `233` hardcodes Pigasus-specific `10E-6 * 400E6` (`4000s`) `GT` threshold on `latency_recorder`, and `fifo_flit.h` lacks `add_stat()`.
8. **`source_trace` Rounding, Truncation & EOF Bug ([`src/source_trace.cpp:36, 71, 118, 120, 132`](../src/source_trace.cpp#L71-L133))**
   - `next = sc_core::sc_time::from_seconds(std::round(next.to_seconds()))` snaps sub-second timestamps to integer seconds.
   - `while (trace_file.good())` reads an extra blank line after the trailing newline, emitting a phantom `0`-work packet.
   - `(uint64_t)` cast truncates fractional work `< 1`.
9. **`faas_mm_interface::free()` Stale Extensions ([`src/faas_module.cpp:22-35`](../src/faas_module.cpp#L22-L35))**
   - Clears `faas_extension`, but leaves `trace_extension::params` and `routing_extension::routes` populated on pooled transactions.
10. **`recorder` Type-Punning, Modifiers, `MIN` & Windowing ([`include/recorder.h`](../include/recorder.h), [`src/recorder.cpp`](../src/recorder.cpp), [`src/faas.cpp`](../src/faas.cpp))**
    - **Type mismatches**: [`src/source_trace.cpp:149-150, 178-179`](../src/source_trace.cpp#L149-L179) constructs `data_type::UINT`, calls `add_stats<sc_time>`, and passes `uint64_t` to `record_event`; [`include/fifo.h:47-53`](../include/fifo.h#L47-L53) & [`src/fifo.cpp:169, 185`](../src/fifo.cpp#L169-L185) construct `data_type::UINT` (4B), call `add_stats<uint64_t>` (8B), and record `unsigned` (4B).
    - **`stat_type::MIN` unimplemented**: Declared and mapped in `stat_string`, but missing from all switches (`SC_REPORT_ERROR`).
    - **Modifiers (`GT`/`LT`)**: `get_stat(MEAN/VAR, mod)` divides by unfiltered `COUNT(NONE)` instead of `COUNT(mod)`; `add_stat` doesn't auto-add `{SUM, mod}`; adding multiple `GT`/`LT` thresholds on one stat overwrites `stats_list[{type, mod}]`.
    - **`TIME_AVERAGE` across `clear_stats()`**: `reset_data(..., TAVG)` resets `tavg_value` & `start_time` without updating `tavg->time` to `sc_time_stamp()`, and `get_stat(TIME_AVERAGE)` returns `0` when `count == 0` without integrating trailing duration.
    - **`windowed_stats == true` blanks final `stats.json`**: [`src/faas.cpp:137-149`](../src/faas.cpp#L137-L149) clears stats after the last window before calling `print_stats("stats")`.
    - **`recorder::~recorder()`** does not erase `this` from `recorder_map`.
    - **`faas::print_stats`** (`src/faas.cpp:78`) pops `'['` on empty `recorder_map`, producing invalid JSON.
    - **`validate_stats()`** is never called and lacks `break;` after `case stat_type::MEAN:`.
11. **`router` `module_map` Index Swap ([`src/noc_utils/router.cpp:80-86`](../src/noc_utils/router.cpp#L80-L86))**
    - Member `crossbar_switch("crossbar")` constructs and pushes to `module_map` before `router` pushes itself, swapping their `module_map` indices (`trace` property routing & Graphviz node coloring use the wrong object/type).
12. **Server & Sink Bugs**
    - [`src/server_flit.cpp:11-30, 53-62`](../src/server_flit.cpp#L11-L62): `utilization_recorder` logs `1` and `0` at the same timestamp (always `0`); `wait(next_free_time - sc_time_stamp())` before `transaction_in_progress = true` allows concurrent callers to overwrite `current_transaction`; `if` used instead of `while` on `transaction_done`.
    - [`src/pipelined_server.cpp`](../src/pipelined_server.cpp): Never records `0` for `utilization`, never records `throughput` or `backpressure`, passes redundant `COUNT` to `add_stats` (warning), never resets `delay = SC_ZERO_TIME` in `send_process()`.
    - [`src/sink.cpp:23, 26, 43, 101`](../src/sink.cpp#L23-L112): `throughput_recorder` is never recorded (`0.0`); duplicate `utilization_recorder` event in `else` branch; `latency_recorders` map entries leaked in `~sink()`.
    - [`src/fusion_server.cpp:11, 43`](../src/fusion_server.cpp#L11-L44): Shares raw `faas_extension*` instead of `clone()` (double-free risk) and uses `if` instead of `while` on `fuse_count_remaining[socket_id] == 0`.
    - [`src/replicate.cpp:32-47, 60-61`](../src/replicate.cpp#L32-L61): Accumulates `delay` across output sockets, leaves `total_packets_sent` uninitialized, lacks a destructor.
    - [`src/parallel_server.cpp`](../src/parallel_server.cpp): `packet_received` waits `delay` without resetting `delay = SC_ZERO_TIME`; `send_process` never resets `delay`.
13. **Uninitialized Pointers, `delete` Mismatches & `property`/`trace`/`distribution` Bugs**
    - `new unsigned char[...]` freed with `delete` instead of `delete[]` in `fifo.cpp`, `fifo_flit.cpp`, `server.cpp`, `server_flit.cpp`, `pipelined_server.cpp`, `parallel_server.cpp`, `fusion_server.cpp`.
    - Uninitialized `distribution` / `distributions` / `burst_count` / `mod_set` / `prop_set` / socket module pointers in `clocked_source`, `clocked_sink`, `stochastic_route_modifier`, `fork_dd`, `fork_burst`, `trace`, `faas_sockets.h` (several trigger `delete` on garbage pointers).
    - [`include/property.h:38`](../include/property.h#L38): `property::set()` logs the *new* `value` twice instead of old then new.
    - [`src/trace.cpp:158, 196, 213`](../src/trace.cpp#L158-L213): `cmd::END` sets `return_line = line_number` instead of restoring; `csv.substr(oldpos, pos)` uses end index as length; missing `nullptr` checks after `strtok_r`.
    - [`src/distribution/faas_on_off.cpp:12, 44-64`](../src/distribution/faas_on_off.cpp#L12-L64): Default constructor + `set_param()` leave `current_state` & `count` uninitialized.

---

## P2 — Pigasus Models, Scripts, Plotting & Warnings

14. **Pigasus C++ Issues (`pigasus/src/*.cpp`)**
    - `while (!file.eof())` duplicates the last number when reading `mod_sizes`/`fifo_sizes` across 10 files (`3d_rendering.cpp`, `paper_example*.cpp`, `pigasus_fifo_opt.cpp`, `pigasus_server_opt*.cpp`, `pigasus_fccm*.cpp`, `rapidd_pt0.cpp`, `type1_pt0.cpp`), and lacks length validation before indexing `mod_sizes[i]` / `fifo_sizes[i]`.
    - `rapidd_pt0.cpp:199-202, 288-289, 300-306` & `type1_pt0.cpp:199-202`: Destructors leak child modules, and `rapidd_pt0.cpp` binds both `nfpm_flit_fifo->full` and `nfpm_fingerprint_fifo->full` to `fifo_full[0]`.
    - `pigasus_flit_fifo.cpp:164`: Binds `blocked_sockets[1]` to `pg_fork_blocked[0]` twice.
    - `pigasus_server_opt.cpp` & `pigasus_fifo_opt.cpp`: `stage` subclasses omit `module_map` registration and `set_module_done(true)`.
    - `pigasus_full.cpp`: Empty `int main() {}`.
15. **Broken Scripts & Plotters**
    - `pigasus/scripts/optimize_overload_pt0.1*.py`: Invoke nonexistent `build/overload_pt0`.
    - `pigasus/scripts/extract_fifos_rapidd.py`: Searches `traces/rapidd/` for traces located in `traces/overload/`.
    - `pigasus/scripts/optimize_paper_example_pt0.1.py`: Passes `paper_example_old` args (`<latency_cutoff>`) to `build/paper_example` and expects `flit_count`.
    - `pigasus/scripts/optimize_rapidd_pt0.1_onestage.py`: `MAX_SIZES` has 12 items instead of 14 (out-of-bounds read in `rapidd_pt0.cpp`).
    - `pigasus/scripts/optimize_server_pt0.py`: Passes 3 args to `pigasus_server_opt_pt0` (requires `argc >= 5`).
    - [`pigasus/run.sh`](../pigasus/run.sh): References missing `outputs/optimize_server_pt0_10u/`.
    - `pigasus/plotting/fifo_latency_time.py`: Looks for `'latency'` counter name, missing `fifo`'s `"flit_count"`.
    - [`src/faas.cpp:208, 221`](../src/faas.cpp#L208-L221), [`src/plot_scripts/plotter.py:40, 44`](../src/plot_scripts/plotter.py#L40-L44), [`src/plot_scripts/event_plotter.py:40-43`](../src/plot_scripts/event_plotter.py#L40-L43): Hardcoded `../src/plot_scripts/` path; `plotter.py` reads comma-separated `.dat` with `sep=' '` and compares title-cased axis names; `event_plotter.py` indexes `ax[i][0]` (`IndexError` for `>1` plot).
16. **Compiler Warnings & Double `sc_stop()`**
    - `src/faas_module.cpp:135` switch misses `FAAS_PIPELINED_SERVER`, `FAAS_FUSION_SERVER`, `FAAS_ROUTE_MODIFIER_RR`, `FAAS_REPLICATE`, `FAAS_STAGE` (`-Wswitch`).
    - `src/faas.cpp:242` and `src/faas_module.cpp:133-169` pass string literals to `agsafeset(..., char*, ...)` (`-Wwrite-strings`).
    - `src/faas.cpp:142-146` calls `sc_core::sc_stop()` even after `set_module_done(true)` already stopped the simulation (`W545` warning).
