# Build System & Verification Matrix

[← Back to Index](index.md)

---

## SystemC Linker Configuration

On hosts where **SystemC 3.0.3** is installed in `/usr/local` alongside another system-packaged SystemC in `/usr/lib*`, `g++` searches `/usr/local/include` first while `ld` searches system library directories before `/usr/local/lib` unless told otherwise.

[`Makefile`](../Makefile), [`tests/Makefile`](../tests/Makefile), and [`pigasus/Makefile`](../pigasus/Makefile) compile with `-std=c++17`, and [`tests/Makefile`](../tests/Makefile) / [`pigasus/Makefile`](../pigasus/Makefile) include `-L/usr/local/lib -Wl,-rpath,/usr/local/lib` in `LDFLAGS` and order `-lrapidq` before `-lsystemc` in `LDLIBS` so `make -C tests all` and `make -C pigasus all` link and run against `/usr/local/lib/libsystemc`.
*(Note: `SC_HAS_PROCESS` in module headers is deprecated in IEEE 1666-2023 / SystemC 3.0; on stricter compilers it can be suppressed with `-DSC_ALLOW_DEPRECATED_IEEE_API` or removed if SystemC 2.3.x compatibility is not needed.)*

---

## Build Targets

| Target Set | Command | Output |
| :--- | :--- | :--- |
| Core library | `make -j$(nproc)` | Static archive `lib/librapidq.a` (compiled with `-Wall -std=c++17`). |
| Unit & integration tests | `make test` (or `make -C tests all`) | Builds binaries in `tests/build/` and runs `tests/run_tests.py`. |
| Pigasus & paper models | `make -j$(nproc) -C pigasus all` | Builds all benchmark binaries in `pigasus/build/`. |

---

## Test Execution Matrix (`tests/build/*`)

Run from `tests/` (note: `tests/run_tests.py` pipes `"0\n"` to stdin for interactive prompts and enforces a timeout per binary).

### No-Argument Smoke Targets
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

### Assertion-Based Unit Tests
- `unit_recorder_test` (`recorder` stats, `MIN`, multiple `GT`/`LT` modifiers, `TIME_AVERAGE` across `clear_stats()`, `windowed_stats`, `property`, `trace` CSV helpers, `rapidq_on_off`)
- `unit_fifo_trace_test` (`source_trace` sub-second timestamps, EOF handling, fractional drops, `rapidq_mm_interface` extension reset, `fifo::full` overflow, `fifo_flit` underflow guard & `add_stat()`)
- `unit_routing_server_test` (`server_flit`, `pipelined_server`, `parallel_server`, `replicate`, `fusion_server`, `fork_rr`, `route_modifier_rr`, `router`, `trace` `repeat`/`end`)
### Parameterized Tests Requiring CLI Arguments
| Binary | Example Invocation | Behavior Without Args |
| :--- | :--- | :--- |
| `merge_test` | `build/merge_test 10` | Unbounded simulation (`source` has `max_count = -1`). |
| `pigasus_arch_simple` | `build/pigasus_arch_simple 10` | Defaults to `100000` s. |
| `mesh_placement_linear` | `build/mesh_placement_linear 10 0 1 2 3` | Prints usage and exits `1` if `argc != 6`. |
| `mvm` | `build/mvm mvm_test_run 1` | Prints usage and exits `1` if `argc < 2`. |
| `mvm_multitenant` | `build/mvm_multitenant mvm_mt_run 1` | Prints usage and exits `1` if `argc < 2`. |

---

## Pigasus Sample CLI Invocations

Run from `pigasus/`:

- `build/paper_example traces/paper_example/1.csv mod_sizes.txt fifo_sizes.txt` (and 2-arg form omitting `fifo_sizes.txt`)
- `build/paper_example_old traces/paper_example/1.csv mod_sizes.txt 10E-6`
- `build/3d_rendering traces/3d_rendering/small_small.csv mod_sizes.txt fifo_sizes.txt`
- `build/pigasus_fccm traces/mixed-5.csv 5 <12-entry mod_sizes> <8-entry fifo_sizes>`
- `build/pigasus_fccm_flit <mixed-5.csv> 5 <12-entry mod_sizes> <8-entry fifo_sizes>`
- `build/pigasus_server_opt`, `build/pigasus_server_opt_pt0`, `build/pigasus_fifo_opt`, `build/rapidd_pt0`, `build/type1_pt0`, `build/pigasus_flit_fifo` (invoke without arguments or see `pigasus/src/*.cpp` for usage).
