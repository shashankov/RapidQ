# FAAS Knowledge Base — Index

Top-level index for the **FPGA-as-a-System Simulator (FAAS)** repository (`/home/sobla/workspace/faas`, `main` @ `e78c4e0`).

## Topic Map

| Topic File | Contents |
| :--- | :--- |
| [rapidq-paper.md](rapidq-paper.md) | **RapidQ (IISWC 2026)** paper summary: server timing ($\alpha + n\beta$), NNZ sparsity workload model, front-to-back co-tuning, and mapping to repo benchmarks. |
| [architecture.md](architecture.md) | Simulation kernel (`faas`, `faas_module`), TLM-2.0 memory manager & extensions, instrumented sockets, `recorder` stats, `property`, `trace`, and distributions. |
| [modules.md](modules.md) | Reference catalog of all core simulator modules: sources, sinks, FIFOs, servers, forks, merge, replicate, route modifiers, monitors, and NoC blocks. |
| [pigasus.md](pigasus.md) | `pigasus/` architecture case studies (Pigasus IDS, RAPIDD, Type1, 3D rendering, paper example), Python sizing optimizers, plotting scripts, and trace suites. |
| [build-and-tests.md](build-and-tests.md) | Build toolchain, dual-SystemC ABI linker issue (`-L/usr/local/lib`), 27-test execution matrix, and `pigasus/` sample run checks. |
| [git-status.md](git-status.md) | Git commit history (55 commits across 5 development phases) and full breakdown of uncommitted modifications, deletions, and untracked files. |
| [known-issues.md](known-issues.md) | Prioritized list of bugs, broken assets, type mismatches, and compiler warnings (`P0`–`P2`) with exact file/line references. |

---

## Quick Search Index (By Symbol / Concept / Directory)

- **RapidQ Paper (IISWC 2026), Timing/Sparsity Models & Co-Tuning Flow**: [rapidq-paper.md](rapidq-paper.md)
- **Simulation Loop, Warmup, Windowing, Graphing, JSON Stats**: `faas` → [architecture.md](architecture.md#global-controller-faas)
- **Module Registry, Memory Manager (`mm`), Extensions (`faas_extension`, `routing_extension`, `trace_extension`)**: `faas_module`, `faas_mm_interface` → [architecture.md](architecture.md#base-module-memory-manager--tlm-extensions)
- **Stats Aggregation, Modifiers (`GT`/`LT`), `.dat` Traces**: `recorder` → [architecture.md](architecture.md#statistics-properties--dynamic-traces)
- **Runtime `.trc` Property Scripting**: `trace` → [architecture.md](architecture.md#statistics-properties--dynamic-traces)
- **Traffic / Latency Distributions (`constant`, `exponential`, `on_off`)**: `faas_distribution_base` → [architecture.md](architecture.md#distributions)
- **Traffic Generators & Consumers**: `source`, `source_mm`, `source_trace`, `closed_sys_source`, `clocked_source`, `sink`, `clocked_sink`, `dummy_*` → [modules.md](modules.md#sources--sinks)
- **Queues & Processing Elements**: `fifo`, `fifo_flit`, `server`, `server_flit`, `pipelined_server`, `parallel_server`, `fusion_server` → [modules.md](modules.md#buffers--servers)
- **Routing, Splitting, Merging, Replication**: `fork*`, `merge`, `replicate`, `passthrough`, `socket_monitor`, `*route_modifier*` → [modules.md](modules.md#flow-control-routing--monitoring)
- **Networks-on-Chip (`mesh_2d`, `double_ring`, `router`, `crossbar`, `routing_table`)**: `noc_utils/` → [modules.md](modules.md#network-on-chip-noc_utils)
- **Pigasus, FCCM, RAPIDD, 3D Rendering, Paper Example**: `pigasus/src/`, `pigasus/scripts/` → [pigasus.md](pigasus.md)
- **Why `tests/` & `pigasus/` Fail Linking Without `-L/usr/local/lib`**: Dual SystemC ABI → [build-and-tests.md](build-and-tests.md#systemc-abi-linker-issue)
- **Broken Tests (`nfpm`, `overflow_flit_test`) & CLI Args**: Test Matrix → [build-and-tests.md](build-and-tests.md#test-execution-matrix)
- **Committed vs. Uncommitted Changes**: Git Audit → [git-status.md](git-status.md)
- **Bugs to Fix (`fifo::full`, `recorder` type-punning, `source_trace` rounding/EOF, etc.)**: Issue Tracker → [known-issues.md](known-issues.md)

---

## Repository Layout

```text
faas/
├── Makefile                  # Builds static library lib/libfaas.a
├── README.md                 # Build & usage documentation
├── kb/                       # Local Knowledge Base (this directory)
├── include/                  # Core headers (modules, distributions/, noc_utils/)
├── src/                      # Core implementations & src/plot_scripts/
├── lib/                      # Built archive libfaas.a
├── tests/                    # 27 test/example topologies, traces/, outputs/
└── pigasus/                  # Case studies, DSE scripts/, plotting/, traces/
```

## Quick Commands

```bash
# Core library
make

# Tests (add -L/usr/local/lib if distro + /usr/local SystemC installations conflict)
make -C tests LDFLAGS="-I../include -L../lib -L/usr/local/lib" all
(cd tests && build/fifo_test)

# Pigasus models
make -C pigasus LDFLAGS="-I../include -L../lib -L/usr/local/lib" all
```
