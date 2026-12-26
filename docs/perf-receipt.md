# Performance Verification Receipt

This document tracks measured performance, allocation, leak, and memory receipts across the 6-PR optimization roadmap for `tic-tac-toe`.

Canonical timings are recorded from GitHub Actions (`ubuntu-latest`) CI runs so PR-to-PR comparisons stay apples-to-apples. Deterministic counts (allocations, leaked allocations, leaked bytes) are verified both locally and in CI.

## Roadmap & Progressive CI Gates

| PR | Focus | CI Leak / Sanitizer Gate |
| --- | --- | --- |
| PR 1 | Validation harness, headless core decoupling, C++17 & baseline receipt | Report-only (baseline) |
| PR 2 | `Board` inline `std::array<Cell, 9>`, `constexpr` win lines & stack value iterators | Fail on `board_ops` leaks + headless `Board` ASan/LSan |
| PR 3 | `UnbeatableStrategy` in-place DFS & `GameController` strategy ownership | Full zero-leak gate + headless ASan/LSan + exhaustive unbeatable test |
| PR 4 | Alpha-beta pruning, move ordering & transposition cache (cold + warm `k=9`) | Full zero-leak gate + headless ASan/LSan + exhaustive unbeatable test |
| PR 5 | `NaiveStrategy` non-blocking GUI timer & draw-check cleanup | Full zero-leak gate + headless ASan/LSan |
| PR 6 | GUI pixmap cache, unused asset removal & incremental parallel release build | Full zero-leak gate + binary/resource size + build time |

## Reproduce Locally

```sh
make -C benchmarks test
make -C benchmarks bench
```

Each benchmark case runs in its own subprocess via `benchmarks/run_bench.sh` so the baseline `minimax_k9_cold` leak is reclaimed by the OS before subsequent cases run. `minimax_k9_warm` probes a single cold run first and skips the second call whenever the warm-up leaks more than 100 MiB (preventing OOM on baseline PR 1–2).

## PR #1 Baseline

- Status: pending canonical `ubuntu-latest` CI run.
- Build flags: `g++ -std=c++17 -O2 -Wall -Wextra -DTICTACTOE_HEADLESS -I../include`
