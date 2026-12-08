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

**Workaround** (verified for all 27 test targets and all 12 pigasus targets):
```bash
make -C tests LDFLAGS="-I../include -L../lib -L/usr/local/lib" all
make -C pigasus LDFLAGS="-I../include -L../lib -L/usr/local/lib" all
```
(At runtime, `/etc/ld.so.conf` already prioritizes `/usr/local/lib`, so `ldd` resolves `/usr/local/lib/libsystemc-2.3.3.so`.)

---

## Build Status

| Target Set | Command | Status | Notes |
| :--- | :--- | :--- | :--- |
| Core library (`lib/libfaas.a`) | `make` | **PASS** (exit 0) | Warnings: `-Wwrite-strings` in `faas.cpp:242`, `faas_module.cpp:133-169`; `-Wswitch` in `faas_module.cpp:135`. |
| Tests (27 binaries) | `make -C tests all` (bare) | **FAIL** (link) | Dual-SystemC ABI mismatch (`cxx201402L` vs `cxx201703L`). |
| Tests (27 binaries) | `make -C tests LDFLAGS="-I../include -L../lib -L/usr/local/lib" all` | **PASS** (exit 0) | All 27 targets compile and link cleanly. |
| Pigasus (12 binaries) | `make -C pigasus LDFLAGS="-I../include -L../lib -L/usr/local/lib" all` | **PASS** (exit 0) | All 12 targets compile and link cleanly. |

---

## Test Execution Matrix (`tests/build/*`)

Run from `tests/` (with `4s` timeout per binary and `"0"` piped to stdin for interactive prompts).

### Passing With No Arguments (`20` targets, exit 0)
- `bursty_fast-slow_path`
- `clocked_source_sink`
- `closed_system_test`
- `double_ring_test`
- `fast-slow_path`
- `fifo_mm_test`
- `fifo_test`
- `fifo_trace_test` *(emits `W545 sc_stop has already been called`)*
- `fusion_server_test`
- `mesh_2d_test`
- `on_off_test` *(invokes `../src/plot_scripts/event_plotter.py`)*
- `overflow_trace_test` *(emits `W545`)*
- `parallel_server_test`
- `pipelined_server_test` *(emits `W545`; `server_1`/`server_2`/`target` `throughput` = `0.0` in `stats.pretty.json`)*
- `replicate_test`
- `route_modifier_test`
- `router_test`
- `server_test`
- `server_trace_test` *(emits `W545`)*
- `source_sink`

### Parameterized Tests Passing With CLI Arguments (`5` targets, exit 0)
| Binary | Command Tested | Behavior Without Args |
| :--- | :--- | :--- |
| `merge_test` | `build/merge_test 10` | Unbounded simulation (`source` has `max_count = -1`) -> timed out. |
| `pigasus_arch_simple` | `build/pigasus_arch_simple 10` | Defaults to `100000` s -> timed out at `4s`. |
| `mesh_placement_linear` | `build/mesh_placement_linear 10 0 1 2 3` | Prints usage and exits `1` if `argc != 6`. |
| `mvm` | `build/mvm mvm_test_run 1` | Crashes (`basic_string::_M_construct null not valid`) if `argc < 2`. |
| `mvm_multitenant` | `build/mvm_multitenant mvm_mt_run 1` | Crashes (`basic_string::_M_construct null not valid`) if `argc < 2`. |

### Failing Tests (`2` targets)
| Binary | Error Observed | Root Cause |
| :--- | :--- | :--- |
| `nfpm` | `Error: Trace: Module name: initiator not found` (`src/trace.cpp:74`) | [`tests/traces/src.trc`](../tests/traces/src.trc) line 1 uses `setmod initiator` instead of `setmod top.initiator`. |
| `overflow_flit_test` | `Error: Model: Trace file not found` (`src/source_trace.cpp:158`) | `tests/traces/overflow_flit_test.csv` was deleted in uncommitted changes (`overflow_flit_test.bk.csv` still exists). |

---

## Pigasus Sample Run Verification

- `build/paper_example traces/paper_example/1.csv mod_sizes.txt fifo_sizes.txt` → **exit 0** *(logs trailing EOF dummy packet `Flit server work: 0 Flit FIFO size: 0`)*.
- `build/3d_rendering traces/3d_rendering/small_small.csv mod_sizes.txt fifo_sizes.txt` → **exit 0**.
- `build/pigasus_fccm traces/mixed-5.csv 5 <12-entry mod_sizes> <8-entry fifo_sizes>` → **exit 0**.
- `build/pigasus_fccm_flit <100-line mixed-5.csv> 5 <12-entry mod_sizes> <8-entry fifo_sizes>` → **exit 0** *(note: passing the 1-line `pigasus/mod_sizes.txt` causes out-of-bounds read → `fifo_flit` `Outgoing packet size is not zero` error)*.
