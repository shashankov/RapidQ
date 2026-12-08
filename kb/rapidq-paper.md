# RapidQ Paper Overview & Repo Mapping (IISWC 2026)

[← Back to Index](index.md)

> **Paper:** *RapidQ: Queueing-based Performance Modeling Framework for Rapid Simulation and Automated Tuning of Input-Dependent Streaming FPGA Pipelines*  
> **Authors:** Shashank Obla (CMU), Bin Li (Intel), James C. Hoe (CMU)  
> **Venue:** 2026 IEEE International Symposium on Workload Characterization (IISWC), pp. 663–674, DOI: `10.1109/IISWC71020.2026.00063`

---

## 1. Motivation & Core Idea

Input-dependent streaming FPGA pipelines (e.g., 3D rendering, network intrusion detection) exhibit workload-dependent control flow, burstiness, early-exit paths, and intra-element sparsity. Static HLS models cannot capture transient queueing/backpressure dynamics, while RTL and cycle-accurate HLS simulators are too slow to co-tune **buffer depths** and **module throughputs (unroll factors)** across long real-world traces.

**RapidQ** decouples functionality from timing:
1. **Model Capture** (one-time per design): Translate the streaming HLS dataflow graph into a lightweight SystemC/TLM-2.0 queueing network using RapidQ primitives (`fifo`/`fifo_flit`, `server`/`server_flit`, `fork`, `merge`, `replicate`, `fusion_server`).
2. **Workload Capture** (one-shot per trace): Run a functional simulation instrumented at module/buffer boundaries to extract a parameter-independent **Trace Model** (per-packet flit counts, rule counts, or sparsity histograms).
3. **Rapid Queueing Simulation**: Replay the trace model through the RapidQ simulator (`source_trace` + `trace_extension`) across any combination of buffer sizes and module throughputs without re-running functional simulation.
4. **Automated Co-Tuning**: Optimize module unroll factors and FIFO capacities jointly to meet throughput/latency targets with minimal FPGA area.

---

## 2. Three-Component RapidQ Performance Model

### A. Server Timing Model
For streaming HLS kernels with an outer packet loop and an unrolled/pipelined inner flit loop, inter-packet delay is modeled as:
$$\alpha + n\beta$$
- $n$: flits per packet (governed by workload and `UNROLL` factor)
- $\beta$: inner-loop Initiation Interval (II)
- $\alpha$: fixed inter-packet overhead (e.g., Read-After-Write memory dependence between consecutive triangles in 3D Rendering's zculling kernel)

### B. Workload Model & Sparsity
- For dense/uniform kernels, $n$ scales directly as $\text{flits} / \text{UNROLL}$.
- For irregular parallelism (e.g., variable-width pixel rows in zculling), intra-element padding creates **sparsity**. RapidQ records a histogram $h[i]$ of Number of Non-Zero (NNZ) elements up to `Max Unroll` and computes effective load for any `Unroll` as:
  $$\text{Load} = \sum_{i=0}^{\text{Max Unroll}} h[i] \left\lceil \frac{i}{\text{Unroll}} \right\rceil$$

### C. System Queueing Model & RapidQ Mapping
| Paper Primitive | RapidQ Implementation |
| :--- | :--- |
| Queue / Buffer | `fifo`, `fifo_flit` ([fifo.h](../include/fifo.h), [fifo_flit.h](../include/fifo_flit.h)) |
| Server / Kernel | `server`, `server_flit`, `pipelined_server`, `parallel_server` |
| Source (trace-driven) | `source_trace` + `trace_extension` ([source_trace.h](../include/source_trace.h)) |
| Sink | `sink` ([sink.h](../include/sink.h)) |
| Fork / Early-Exit / Overflow | `fork_dd`, `fork_overflow`, `fork_rr`, `fork_burst` |
| Merge / Replicate / Join | `merge`, `replicate`, `fusion_server` |

---

## 3. Automated Co-Tuning & Resource Model

- **Resource Cost Function**:
  $$\text{Cost} = f_{\text{logic}} + f_{\text{SRAM}} + f_{\text{DSP}} < 3 \quad (f_{\text{logic}} < 1,\; f_{\text{SRAM}} < 1,\; f_{\text{DSP}} < 1)$$
  - Module resources are pre-characterized from HLS synthesis reports across unroll configurations.
  - Shallow FIFOs ($\le 32$) use logic; deeper FIFOs use Altera M20K SRAMs ($1024\times 20$-bit or $512\times 40$-bit):
    $$\#\text{SRAM} = \min\left(\lceil \text{Width}/40 \rceil \lceil \text{Depth}/512 \rceil,\; \lceil \text{Width}/20 \rceil \lceil \text{Depth}/1024 \rceil\right)$$
- **Greedy Front-to-Back Tuning**:
  1. *Establish Worst-Case Throughput*: Start at max module throughput and minimum buffer; increase buffer if needed to meet target.
  2. *Iterate Module Throughput*: Step down module throughput; verify feasibility with unbounded buffer, then binary-search minimum buffer depth.
  3. *Cost Minimization*: Stop when infeasible or total resource cost strictly increases, relaxing strict per-stage isolation via backpressure propagation.

---

## 4. Paper Benchmarks & Evaluation Summary

1. **3D Rendering (Rosetta Benchmark)**
   - **Repo files**: [`pigasus/src/3d_rendering.cpp`](../pigasus/src/3d_rendering.cpp), [`pigasus/scripts/optimize_3d.py`](../pigasus/scripts/optimize_3d.py), [`pigasus/traces/3d_rendering/`](../pigasus/traces/3d_rendering)
   - **Pipeline**: `raster_fifo -> raster_server -> zculling_fifo -> zculling_server -> sink` (144 FPS target).
   - **Highlights**: Models memory-dependence $\alpha$ (`latency_function`) and NNZ sparsity histogram (`count1..count63`), achieving $<3\%$ worst-case error vs. Terasic DE10-Agilex FPGA execution.
2. **Multi-String Matching (Pigasus 100 Gbps IDS)**
   - **Repo files**: [`pigasus/src/pigasus_fccm.cpp`](../pigasus/src/pigasus_fccm.cpp), [`pigasus_fccm_flit.cpp`](../pigasus/src/pigasus_fccm_flit.cpp), [`pigasus_server_opt_pt0.cpp`](../pigasus/src/pigasus_server_opt_pt0.cpp), [`pigasus_fifo_opt.cpp`](../pigasus/src/pigasus_fifo_opt.cpp), [`pigasus/scripts/optimize_pigasus.py`](../pigasus/scripts/optimize_pigasus.py), [`pigasus/traces/`](../pigasus/traces) (`mixed-1..5`, `normal-7`, `normal-12` Stratosphere traces + Snort ruleset).
   - **Pipeline**: Fast Pattern Matcher (`fpm_flit` + 8-lane `fpm_rule` with `replicate` & `fusion_server`) → Header Matcher (`pg`) → Conjunct Pattern Matcher (`nfpm` with early-exit `fork_dd` & `fork_overflow`) → `cpu`.
3. **Headline Results (Agilex 7 @ 400 MHz, Intel oneAPI 2023.2 / Quartus Pro 21.2)**:
   - **Accuracy**: Within **3%** of FPGA hardware execution.
   - **Speed**: **>7× faster** than state-of-the-art trace-based HLS simulators (LightningSim, OmniSim) and **>100× faster** than RTL simulation.
   - **Resource Savings**: Up to **42% resource savings** on Multi-String Matching (and significant savings on 3D Rendering) vs. tuning buffers only (Fixed Module) or modules only (Minimum Buffer).
