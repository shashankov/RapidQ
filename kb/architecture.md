# Core Architecture & Simulation Infrastructure

[← Back to Index](index.md)

FAAS is built on **SystemC 2.3.3** and **TLM-2.0** (`b_transport` blocking transactions). Modules communicate via instrumented TLM sockets, pass pooled payloads with typed extensions, and emit `.dat`, `.json`, and Graphviz `.svg` artifacts.

---

## Global Controller (`faas`)

- **Files**: [`include/faas.h`](../include/faas.h), [`src/faas.cpp`](../src/faas.cpp)
- **Responsibilities**:
  - **Output directory**: `faas::set_output_dir(dir)` creates the directory (`mkdir -p`) and forwards it to `recorder::set_output_dir(dir)`.
  - **Simulation execution**:
    - `faas::run_simulation(window = SC_ZERO_TIME, num_windows = 1, num_warmup_windows = 0, windowed_stats = false)`
      - If `window == SC_ZERO_TIME`, runs `sc_core::sc_start()` until `sc_stop()` or starvation.
      - Otherwise runs `num_warmup_windows` (dumps `warmup_stats.json` and calls `clear_stats()`), then `num_windows` windows, optionally dumping `stats_<i>.json` + clearing stats each window if `windowed_stats == true`, and breaking early when `faas_module::are_all_modules_done()` is true.
    - `faas::run_simulation_interactive(window, num_warmup_windows)` loops reading window counts from `std::cin`.
  - **Stats aggregation & JSON export**:
    - `faas::print_stats(file_prefix)` serializes every `recorder` in `recorder::recorder_map` into `<dir>/<file_prefix>.json` and formats `<dir>/<file_prefix>.pretty.json` via `python3 -m json.tool`.
    - `faas::clear_stats()` resets all recorders.
    - `faas::set_tracked_stat(module_name, metric, stat, stat_func)` creates a meta-recorder (`faas_mean_<module>_<metric>`) with `{SUM, MEAN, VAR, STD}` sampled once per window.
  - **Graphviz topology rendering**:
    - `faas::initialize_graph(graph_name, depth = -1)` opens a directed graph (`rankdir=LR`).
    - `faas::create_graph()` lays out with `sfdp` and writes `<dir>/<graph_name>.svg`.
  - **Plotting wrappers**: `faas::plot(...)` and `faas::event_plot(...)` invoke `../src/plot_scripts/plotter.py` and `../src/plot_scripts/event_plotter.py`.
  - **Seeding**: `faas::set_global_seed(seed)` / `faas::get_global_seed()`.

---

## Base Module, Memory Manager & TLM Extensions

- **Files**: [`include/faas_module.h`](../include/faas_module.h), [`src/faas_module.cpp`](../src/faas_module.cpp)

### `faas_mm_interface`
- Pooled `tlm::tlm_mm_interface` (`faas_module::mm`) recycling `tlm_generic_payload` objects.
- `malloc()` pre-attaches a `faas_extension` on newly allocated transactions and calls `trans->acquire()`.
- `free()` deletes `trans->get_data_ptr()` (`delete[]`), calls `trans->reset()`, pushes back to `trans_pool`, and clears `faas_extension::source_id` and `faas_extension::latency_recorder`. *(Note: does not clear `trace_extension` or `routing_extension`; see [known-issues.md](known-issues.md).)*

### TLM-2.0 Extensions
- **`faas_extension`**: `source_id` (`std::vector<unsigned>`), `birth_time` (`sc_time`), `latency_recorder` (`std::vector<recorder*>`), `transaction_id` (`unsigned int`).
- **`routing_extension`**: `routes` (`std::unordered_map<unsigned, unsigned>`) mapping target router/crossbar/NoC `module_id` → output port index.
- **`trace_extension`**: `params` (`std::unordered_map<unsigned, double>`) mapping target `module_id` → per-packet parameter (flit count, work cycles, or route selector).

### `faas_module`
- Base `sc_core::sc_module` for all simulator blocks.
- Assigns sequential `module_id = module_count++`, appends `false` to `module_done_vec`, sets `module_name_map[this->name()] = module_id`, and seeds `this->generator` with `faas::get_global_seed() + module_id`.
- `before_end_of_elaboration()` creates a Graphviz node colored by `module_map[module_name_map[name]].first` (`faas_module::type`).
- `set_module_done(bool done)` updates `module_done_vec[module_id]`; when all entries are `true`, calls `sc_core::sc_stop()`. `are_all_modules_done()` returns whether all entries are `true`.
- Provides `replace_distribution(...)`, virtual `set_property(name, value)`, and template `add_stat(...)` stub.

---

## Instrumented Sockets

- **File**: [`include/faas_sockets.h`](../include/faas_sockets.h)
- Wraps standard TLM-2.0 sockets (`faas_initiator_socket`, `faas_target_socket`, `faas_simple_initiator_socket`, `faas_simple_target_socket`, `faas_multi_passthrough_initiator_socket`, `faas_multi_passthrough_target_socket`).
- On `bind()`, records the peer `faas_module*` (`target_module` / `initiator_module` / `target_modules` / `initiator_modules`) so modules can create Graphviz edges (`make_edge`) during `start_of_simulation()`.

---

## Statistics, Properties & Dynamic Traces

### `recorder`
- **Files**: [`include/recorder.h`](../include/recorder.h), [`src/recorder.cpp`](../src/recorder.cpp)
- Registers globally in `recorder::recorder_map` under `module_name + "_" + info`.
- Opens `<dir>/<module_name>_<info>.dat` if `verbosity <= sc_core::sc_report_handler::get_verbosity_level()`.
- **Enums**:
  - `data_type`: `SC_TIME`, `DOUBLE`, `TAVG`, `STRING` (default), `UINT`.
  - `stat_type`: `MEAN`, `TIME_AVERAGE`, `MAX`, `MIN` *(declared, unimplemented)*, `VAR`, `STD`, `COUNT`, `THROUGHPUT`, `SUM`.
  - `modifier_type`: `NONE`, `GT`, `LT`.
- **API**:
  - `add_stat<T, MOD_DATA_T>(type, mod = NONE, params = {})`
  - `add_stats<T>({...})` (adds with `modifier_type::NONE`)
  - Both automatically add `{stat_type::COUNT, modifier_type::NONE}`.
  - `record_event<T, MOD_DATA_T>(time_val, val, mod_val, msg = "")` filters stats by `mod_val` against `params_list[{type, mod}]` and updates active accumulators.
  - `get_stats()` serializes all `(stat, modifier)` pairs to JSON (`"NaN"` / `"Inf"` / numeric value).

### `property<T>` & `property_unrecorded<T>`
- **File**: [`include/property.h`](../include/property.h)
- `property<T>` implicitly converts to `T&` and owns a `recorder(file_prefix, name, SC_FULL)` that records value updates in `set(value)`.
- `property_unrecorded<T>` omits the recorder.

### `trace`
- **Files**: [`include/trace.h`](../include/trace.h), [`src/trace.cpp`](../src/trace.cpp)
- `sc_module` with an `SC_THREAD(trace_process)` reading `.trc` command scripts:
  - `wmode det|exp`: deterministic or exponential inter-event waits.
  - `setmod <module_name>`, `setprop <prop_name>`: sets current target module & property.
  - `setall <mod> <prop> <val>` / `setval <val>`: immediate property update via `faas_module::set_property`.
  - `<sc_time_str> <val>`: waits `sc_time_str` then updates current module/property.
  - `repeat <N>` ... `end`: repeats block `N` times (`-1` for infinite).
  - `# ...`: comment line.

---

## Distributions

- **Files**: [`include/faas_distribution.h`](../include/faas_distribution.h), [`include/distribution/`](../include/distribution), [`src/distribution/`](../src/distribution)
- **`faas_distribution_base`**: Factory `create_distribution(type_str, param)` supporting:
  - `"constant"` (`faas_constant`): returns `std::max(1.0 / p, 0.0)`.
  - `"exponential"` (`faas_exponential`): samples `std::exponential_distribution<double>(p)` (returns `0` if `p < 0`).
  - `"on_off"` (`faas_on_off`): 2-state Markov-modulated rate `"lambda_h,lambda_l,alpha_h,alpha_l"` using exponential inter-arrival times and geometric state dwell counts.
