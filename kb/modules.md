# Simulator Module Catalog

[← Back to Index](index.md)

All modules below inherit `faas_module` and communicate via TLM-2.0 `b_transport`.

---

## Sources & Sinks

### `source` ([source.h](../include/source.h), [source.cpp](../src/source.cpp))
- **Constructor**: `source(name, double throughput = 1, unsigned long max_count = -1, unsigned int avg_window = 10)`
- **Sockets**: `socket` (initiator)
- **Behavior**: Open-loop generator allocating raw `new tlm_generic_payload` transactions with exponential inter-arrival times; drops packets if downstream `b_transport` blocks past next arrival time.
- **Properties**: `throughput` (`set_property`), `max_count`, `avg_window`.
- **Recorders**: `throughput` (`inst_throughput`, `SC_HIGH`), `latency` (`SC_FULL`, attached to `faas_extension`).

### `source_mm` ([source_mm.h](../include/source_mm.h), [source_mm.cpp](../src/source_mm.cpp))
- **Constructor**: `source_mm(name, std::string throughput = "", unsigned long max_count = -1, unsigned int avg_window = 10)`
- **Sockets**: `socket` (initiator)
- **Behavior**: Open-loop pooled-MM (`faas_module::mm`) generator using `faas_distribution_base` (defaults to `"exponential"`).
- **Properties**: `max_count`, `avg_window`; `set_property` supports `"throughput"` and `"distribution"`.
- **Recorders**: `inst_throughput` (`SC_FULL`), `latency` (`SC_HIGH`), `throughput` (`SC_MEDIUM`, `{THROUGHPUT}`), `drop_rate` (`SC_MEDIUM`, `{THROUGHPUT}`).

### `source_trace` ([source_trace.h](../include/source_trace.h), [source_trace.cpp](../src/source_trace.cpp))
- **Constructor**: `source_trace(name, std::string filename, bool is_open_system, unsigned int avg_window = 10)`
- **Sockets**: `socket` (initiator)
- **Behavior**: Abstract CSV trace playback source. Reads CSV header into `trace_fields`, calls subclass hook `process_packet(packet_data, module_params)` per row, and attaches `trace_extension::params` keyed by `module_id`. When `is_open_system == true`, drops missed arrivals; when `false`, advances `next = max(next, sc_time_stamp() + delay)`.
- **Recorders**: `inst_throughput`, `latency`, `throughput` (`THROUGHPUT`), `drop_rate` (`THROUGHPUT`, `SUM`, `MEAN`). *(See [known-issues.md](known-issues.md) for type/rounding/EOF bugs.)*

### `closed_sys_source` ([closed_sys_source.h](../include/closed_sys_source.h), [closed_sys_source.cpp](../src/closed_sys_source.cpp))
- **Constructor**: `closed_sys_source(name, unsigned mpl = 1, unsigned long max_count = -1, unsigned int avg_window = 10)`
- **Sockets**: `initiator` (named `"inititator"`), `target` (return feedback)
- **Behavior**: Closed-loop generator maintaining at most `mpl` in-flight transactions; waits on `not_empty` when `active_packets >= mpl` and measures round-trip latency on `target`.
- **Properties**: `mpl` (`set_property`), `max_count`, `avg_window`.
- **Recorders**: `inst_throughput`, `latency`, `send_throughput`, `recv_throughput`.

### `clocked_source` & `clocked_sink`
- **Files**: [clocked_source.h](../include/clocked_source.h) / [clocked_source.cpp](../src/clocked_source.cpp), [clocked_sink.h](../include/clocked_sink.h) / [clocked_sink.cpp](../src/clocked_sink.cpp)
- **Ports/Sockets**: `clk_in`, `rst_in`, `socket`.
- **Behavior**: Discrete-time geometric-distribution traffic generator and sink synchronized to `sc_clock` period (`throughput` in packets/cycle).

### `sink` ([sink.h](../include/sink.h), [sink.cpp](../src/sink.cpp))
- **Constructor**: `sink(name, std::string throughput = "2")`
- **Sockets**: `socket` (target)
- **Behavior**: Terminal consumer servicing packets according to `distribution` or `trace_extension::params[module_id]`, updating upstream `faas_extension::latency_recorder`s.
- **Properties**: `set_property` supports `"throughput"` and `"distribution"`.
- **Recorders**: `total latency` (`SC_DEBUG`, `SUM`/`MEAN`), per-source `latency from source <id>` (`SC_DEBUG`, `SUM`/`MEAN`), `utilization` (`SC_MEDIUM`, `TIME_AVERAGE`), `throughput` (`SC_MEDIUM`, `THROUGHPUT` — currently never recorded).

### `dummy_source` & `dummy_sink`
- **Files**: [dummy_source.h](../include/dummy_source.h), [dummy_sink.h](../include/dummy_sink.h)
- **Behavior**: Minimal stubs for unused ports on `mesh_2d` / `double_ring` (`dummy_sink` throws `SC_REPORT_ERROR` if a packet arrives).

---

## Buffers & Servers

### `fifo` ([fifo.h](../include/fifo.h), [fifo.cpp](../src/fifo.cpp))
- **Constructor**: `fifo(name, uint64_t fifo_capacity = -1, uint64_t almost_full_offset = 0)`
- **Ports/Sockets**: `sc_out<bool> full`, `target`, `initiator`.
- **Behavior**: Stores incoming transactions in `pkt_fifo` up to `fifo_capacity` units (uses `trace_extension::params[module_id]` as packet size if present, else `1`; capacity `0` acts as zero-cycle bypass). Exposes `add_stat<T>(name, type, mod, params)` for `"occupancy"`, `"max_occupancy"`, and `"latency"` (`flit_count` recorder).
- **Note**: In the current uncommitted working tree, `full.write(1)` and `full.write(0)` are commented out.

### `fifo_flit` ([fifo_flit.h](../include/fifo_flit.h), [fifo_flit.cpp](../src/fifo_flit.cpp))
- **Constructor**: `fifo_flit(name, uint64_t fifo_capacity = -1, uint64_t almost_full_offset = 0)`
- **Ports/Sockets**: `sc_out<bool> full`, `target`, `initiator`.
- **Behavior**: Flit-level FIFO modeling serialization delay (`packet_size` seconds) on ingress (`next_free_time`) and egress (`update_occupancy_thread`), driving `full` when `occupancy + incoming_packet_size - outgoing_packet_size >= almost_full_threshold`.
- **Recorders**: `occupancy`, `max_occupancy` (`MAX`), `latency` (`MAX`, `SUM`, `MEAN`, plus hardcoded `COUNT` `GT 4000s`).

### `server` ([server.h](../include/server.h), [server.cpp](../src/server.cpp))
- **Constructor**: `server(name, std::string throughput = "2")`
- **Ports/Sockets**: `target`, `initiator`, `busy` (optional `sc_out<bool>`).
- **Behavior**: Single-capacity blocking server. Delays by `trace_extension::params[module_id]` if present, else `distribution`, before forwarding via `initiator->b_transport`.
- **Recorders**: `utilization` (`TIME_AVERAGE`), `backpressure` (`TIME_AVERAGE`), `throughput` (`THROUGHPUT`).

### `server_flit` ([server_flit.h](../include/server_flit.h), [server_flit.cpp](../src/server_flit.cpp))
- **Constructor**: `server_flit(name, std::string throughput = "2")`
- **Ports/Sockets**: `target`, `initiator`, `busy`.
- **Behavior**: Paced flit-level server: enforces cooldown `next_free_time` before accepting the next transaction, sends `current_transaction` in `send_process()`, and computes `next_free_time = sc_time_stamp() + latency` after `b_transport` returns.

### `pipelined_server` ([pipelined_server.h](../include/pipelined_server.h), [pipelined_server.cpp](../src/pipelined_server.cpp))
- **Constructor**: `pipelined_server(name, unsigned pipeline_latency, std::string throughput = "2")`
- **Ports/Sockets**: `target`, `initiator`, `busy`.
- **Behavior**: Uses `tlm_utils::peq_with_get` to support up to `pipeline_latency` concurrent in-flight transactions while pacing input acceptance by distribution service interval.

### `parallel_server` ([parallel_server.h](../include/parallel_server.h), [parallel_server.cpp](../src/parallel_server.cpp))
- **Constructor**: `parallel_server(name, std::string throughput = "2", unsigned parallelism = 2)`
- **Sockets**: `target`, `initiator`.
- **Behavior**: Uses `peq_with_get` to service up to `parallelism` transactions concurrently; `set_property` supports `"throughput"`, `"distribution"`, and `"parallelism"`.

### `fusion_server` ([fusion_server.h](../include/fusion_server.h), [fusion_server.cpp](../src/fusion_server.cpp))
- **Constructor**: `fusion_server(name, std::string throughput = "2", std::vector<unsigned> fuse_count = {})`
- **Ports/Sockets**: `targets` (multi-passthrough), `initiator`, `busy`.
- **Behavior**: Waits until `fuse_count[i]` packets arrive on each target socket `i` (default `{1, ...}`), synchronizes all waiting callers via `all_received_events` / `transaction_ready_events`, then services and emits one fused packet.

---

## Flow Control, Routing & Monitoring

### `fork` Hierarchy ([fork.h](../include/fork.h), [src/fork.cpp](../src/fork.cpp))
- **Sockets/Ports**: `target`, `initiators` (multi-passthrough), `sc_in<bool>* blocked_sockets`.
- **Base routing**: Checks `trace_extension::params[module_id]` first, then `routing_extension::routes[module_id]`, otherwise calls virtual `get_socket()`, incrementing `fork_counter_<i>`.
- **Subclasses**:
  - `fork_overflow` ([fork_overflow.h](../include/fork_overflow.h), [src/fork_overflow.cpp](../src/fork_overflow.cpp)): Selects lowest-index socket where `blocked_sockets[i] == false`; waits on `negedge_event()` if all are blocked.
  - `fork_rr` ([fork_rr.h](../include/fork_rr.h), [src/fork_rr.cpp](../src/fork_rr.cpp)): Round-robin across unblocked `blocked_sockets`.
  - `fork_dd` ([fork_dd.h](../include/fork_dd.h), [src/fork_dd.cpp](../src/fork_dd.cpp)): Discrete distribution over `probabilities` (mutable via `set_property("probabilities", csv)`).
  - `fork_burst` ([fork_burst.h](../include/fork_burst.h), [src/fork_burst.cpp](../src/fork_burst.cpp)): Sends geometric-length bursts (`probabilities`) per socket before advancing round-robin.

### `merge`, `replicate`, `passthrough`, `socket_monitor`
- **`merge`** ([merge.h](../include/merge.h), [src/merge.cpp](../src/merge.cpp)): Multi-target to single-initiator arbiter serialized via `send_mutex` and `next_free_time`.
- **`replicate`** ([replicate.h](../include/replicate.h), [src/replicate.cpp](../src/replicate.cpp)): Broadcasts incoming transaction to all `initiators` (cloning via `faas_module::mm`) once all `blocked_sockets` are `false`.
- **`passthrough`** ([passthrough.h](../include/passthrough.h), [src/passthrough.cpp](../src/passthrough.cpp)): Zero-overhead forwarding (`target` → `initiator`).
- **`socket_monitor`** ([socket_monitor.h](../include/socket_monitor.h), [src/socket_monitor.cpp](../src/socket_monitor.cpp)): Logs `(completion_time, start_time)` to `transport.dat` (`SC_FULL`).

### Route Modifiers
- **`route_modifier`** ([route_modifier.h](../include/route_modifier.h), [src/route_modifier.cpp](../src/route_modifier.cpp)): Stamps static `(module_name -> port)` pairs onto `routing_extension::routes`.
- **`route_modifier_rr`** ([route_modifier_rr.h](../include/route_modifier_rr.h), [src/route_modifier_rr.cpp](../src/route_modifier_rr.cpp)): Cycles `routes` round-robin every `period` packets for a target `module_name`.
- **`stochastic_route_modifier`** ([stochastic_route_modifier.h](../include/stochastic_route_modifier.h), [src/stochastic_route_modifier.cpp](../src/stochastic_route_modifier.cpp)): Selects route from `routes` using `std::discrete_distribution<unsigned>(probabilities)`.

---

## Network-on-Chip (`noc_utils/`)

- **`crossbar`** ([crossbar.h](../include/noc_utils/crossbar.h), [src/noc_utils/crossbar.cpp](../src/noc_utils/crossbar.cpp)): N×M switch routing via `routing_extension::routes[module_id]` with per-output `send_mutex` & `next_free_time`.
- **`routing_table`** ([routing_table.h](../include/noc_utils/routing_table.h), [src/noc_utils/routing_table.cpp](../src/noc_utils/routing_table.cpp)): Translates `routes[noc_id]` through lookup vector `table` into `routes[crossbar_id]`.
- **`router`** ([router.h](../include/noc_utils/router.h), [src/noc_utils/router.cpp](../src/noc_utils/router.cpp)): Composite router with `fifo` `input_buffers`, `routing_tables`, `crossbar_switch`, and constant-delay `server` `delay_elements`. Supports hierarchical Graphviz subgraphs via `faas::get_graph_depth()`.
- **`double_ring`** ([double_ring.h](../include/noc_utils/double_ring.h), [src/noc_utils/double_ring.cpp](../src/noc_utils/double_ring.cpp)): Bidirectional shortest-hop ring of `num_routers` 3-port `router`s (port `0` local, `1` clockwise, `2` counter-clockwise).
- **`mesh_2d`** ([mesh_2d.h](../include/noc_utils/mesh_2d.h), [src/noc_utils/mesh_2d.cpp](../src/noc_utils/mesh_2d.cpp)): `num_rows × num_cols` 2D mesh of XY-routed `mesh_router`s (derived from `router`; port `0` local, dynamic directional ports `NORTH`/`EAST`/`SOUTH`/`WEST`).
