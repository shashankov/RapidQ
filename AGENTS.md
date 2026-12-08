# AGENTS.md

Concise operational rules for coding agents working in **RapidQ**.

## Where to Look First

Use [`kb/index.md`](kb/index.md) as the documentation map instead of scanning the repo:
- Architecture, TLM memory manager, `recorder`, `trace`, distributions → [`kb/architecture.md`](kb/architecture.md)
- Module catalog (`source*`, `fifo*`, `*server*`, `fork*`, `noc_utils/`) → [`kb/modules.md`](kb/modules.md)
- RapidQ paper mapping → [`kb/rapidq-paper.md`](kb/rapidq-paper.md)
- `pigasus/` models, optimizers, and plotters → [`kb/pigasus.md`](kb/pigasus.md)
- SystemC linker details, test targets, and sample CLI args → [`kb/build-and-tests.md`](kb/build-and-tests.md)

If an untracked [`kb/local.md`](kb/local.md) file exists in the workspace, check it for machine-specific environment details and local scratch artifacts to leave untouched. Do not add machine-local paths or transient working-tree snapshots to tracked docs (`AGENTS.md`, `README.md`, or tracked `kb/*.md`).

## Build & Verification

Run from the repo root (matches [`.github/workflows/ci.yml`](.github/workflows/ci.yml)):

```bash
make -j$(nproc)                              # Rebuild lib/librapidq.a
make test                                    # Build librapidq.a + tests/ and run tests/run_tests.py
make -j$(nproc) -C pigasus all               # Build all Pigasus/paper targets
python3 -m py_compile pigasus/scripts/*.py pigasus/plotting/*.py src/plot_scripts/*.py
```

**Makefile gotcha:** `tests/Makefile` and `pigasus/Makefile` only trigger top-level `make` when `lib/librapidq.a` is missing, and their `DEPS` only track `rapidq_module.h`, `trace.h`, `property.h`, and `recorder.h`. After editing `src/` or other headers in `include/`, always run top-level `make` (and `make clean -C tests` / `make clean -C pigasus` when headers change) before running binaries.

## Agent Guardrails

- **Compiler & runtime cleanliness:** Keep all C++ builds warning-free under `-Wall -std=c++17`, and ensure `make test` emits no `W545` (`sc_stop()`) warnings.
- **Follow established module/TLM patterns:** Preserve pooled `rapidq_mm_interface` cleanup, `delete[]` for payload buffers, `recorder` `uint64_t`/`double` type alignment, `set_module_type()` registration, and `while (stream >> val)` parsing (see [`kb/architecture.md`](kb/architecture.md)).
- **Preserve SystemC linker flags & working dirs:** Keep `-L/usr/local/lib -Wl,-rpath,/usr/local/lib` and `-lrapidq` before `-lsystemc` in sub-Makefiles, and invoke `tests/` or `pigasus/` binaries from their own directories (see [`kb/build-and-tests.md`](kb/build-and-tests.md)).
- **Keep docs in sync:** Update affected `kb/*.md` files (and `README.md` / `AGENTS.md` if workflows change) when altering modules, build targets, or test commands.
