# Build System & Verification Matrix

[← Back to Index](index.md)

---

## SystemC ABI Linker Issue

On this host, two SystemC 2.3.3 installations exist:
1. `/usr/local/include/systemc*` + `/usr/local/lib/libsystemc-2.3.3.so` (built Aug 7 2023 with **C++14** `cxx201402L`)
2. `/usr/include/systemc*` + `/usr/lib/x86_64-linux-gnu/libsystemc-2.3.3.so` (Ubuntu `libsystemc-dev` built Mar 17 2022 with **C++17** `cxx201703L`)

Because `g++` searches `/usr/local/include` first (with default `-std=gnu++14`), while `ld` searches `/usr/lib/x86_64-linux-gnu` before `/usr/local/lib`, bare `make all` in [`tests/Makefile`](../tests/Makefile) and [`pigasus/Makefile`](../pigasus/Makefile) fails at link time with:
```text
undefined reference to `sc_core::sc_api_version_2_3_3_cxx201402L<&sc_core::SC_DISABLE_VIRTUAL_BIND_UNDEFINED_>::sc_api_version_2_3_3_cxx201402L(sc_core::sc_writer_policy)'
```

**Fix applied**: [`tests/Makefile`](../tests/Makefile) and [`pigasus/Makefile`](../pigasus/Makefile) now include `-L/usr/local/lib` in `LDFLAGS` and order `-lfaas` before `-lsystemc` in `LDLIBS`, so bare `make -C tests all` and `make -C pigasus all` link cleanly.
(At runtime, `/etc/ld.so.conf` already prioritizes `/usr/local/lib`, so `ldd` resolves `/usr/local/lib/libsystemc-2.3.3.so`.)

---

## Build Status

| Target Set | Command | Status | Notes |
| :--- | :--- | :--- | :--- |
| Core library (`lib/libfaas.a`) | `make` | **PASS** (exit 0) | Compiles cleanly with zero `-Wall` warnings. |
| Tests (30 binaries) | `make -C tests all` / `make test` | **PASS** (exit 0) | All 30 targets compile and link cleanly with zero warnings; `make test` runs all 34 checks in parallel. |
| Pigasus (13 binaries) | `make -C pigasus all` | **PASS** (exit 0) | All 13 targets (including `paper_example_old`) compile and link cleanly with zero warnings. |

---

## Test Execution Matrix (`tests/build/*`)

Run from `tests/` (with `4s` timeout per binary and `"0"` piped to stdin for interactive prompts).

### Passing With No Arguments (`22` targets, exit 0)
- `bursty_fast-slow_path`
- `clocked_source_sink`
- `closed_system_test`
- `double_ring_test`
- `fast-slow_path`
- `fifo_mm_test`
- `fifo_test`
- `fifo_trace_test`
- `fusion_server_test`
- `mesh_2d_test`
- `nfpm` *(runs at `SC_FULL` with `100ps` resolution and generates `.png` plots)*
- `on_off_test` *(invokes `event_plotter.py`)*
- `overflow_flit_test`
- `overflow_trace_test`
- `parallel_server_test`
- `pipelined_server_test` *(`server_1`/`server_2`/`target` `throughput` and `utilization` now populated)*
- `replicate_test`
- `route_modifier_test`
- `router_test`
- `server_test`
- `server_trace_test`
- `source_sink`

### Assertion-Based Unit Tests (`3` targets, exit 0)
- `unit_recorder_test` (`recorder` stats, `MIN`, multiple `GT`/`LT` modifiers, `TIME_AVERAGE` across `clear_stats()`, `windowed_stats`, `property`, `trace` CSV helpers, `faas_on_off`)
- `unit_fifo_trace_test` (`source_trace` sub-second timestamps, EOF handling, fractional drops, `faas_mm_interface` extension reset, `fifo::full` overflow, `fifo_flit` underflow guard & `add_stat()`)
- `unit_routing_server_test` (`server_flit`, `pipelined_server`, `parallel_server`, `replicate`, `fusion_server`, `fork_rr`, `route_modifier_rr`, `router`, `trace` `repeat`/`end`)
### Parameterized Tests Passing With CLI Arguments (`5` targets, exit 0)
| Binary | Command Tested | Behavior Without Args |
| :--- | :--- | :--- |
| `merge_test` | `build/merge_test 10` | Unbounded simulation (`source` has `max_count = -1`). |
| `pigasus_arch_simple` | `build/pigasus_arch_simple 10` | Defaults to `100000` s. |
| `mesh_placement_linear` | `build/mesh_placement_linear 10 0 1 2 3` | Prints usage and exits `1` if `argc != 6`. |
| `mvm` | `build/mvm mvm_test_run 1` | Prints usage and exits `1` if `argc < 2`. |
| `mvm_multitenant` | `build/mvm_multitenant mvm_mt_run 1` | Prints usage and exits `1` if `argc < 2`. |

---

## Pigasus Sample Run Verification

- `build/paper_example traces/paper_example/1.csv mod_sizes.txt fifo_sizes.txt` (and 2-arg form omitting `fifo_sizes.txt`) → **exit 0** *(no trailing EOF dummy packet)*.
- `build/paper_example_old traces/paper_example/1.csv mod_sizes.txt 10E-6` → **exit 0**.
- `build/3d_rendering traces/3d_rendering/small_small.csv mod_sizes.txt fifo_sizes.txt` → **exit 0**.
- `build/pigasus_fccm traces/mixed-5.csv 5 <12-entry mod_sizes> <8-entry fifo_sizes>` → **exit 0**.
- `build/pigasus_fccm_flit <100-line mixed-5.csv> 5 <12-entry mod_sizes> <8-entry fifo_sizes>` → **exit 0**.
- `build/pigasus_server_opt`, `build/pigasus_server_opt_pt0`, `build/pigasus_fifo_opt`, `build/rapidd_pt0`, `build/type1_pt0`, `build/pigasus_flit_fifo` → **exit 0**.
