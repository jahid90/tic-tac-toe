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

- Commit measured: `9db1f2717897a842f2ef1331765613f492e1b683`
- CI run: [C/C++ CI #51904351874](https://github.com/jahid90/tic-tac-toe/actions/runs/51904351874)
- Runner: `ubuntu-latest` (`ubuntu-26.04`, image version `20261214.36.1`, GCC 15)
- Build flags: `g++ -std=c++17 -O2 -Wall -Wextra -DTICTACTOE_HEADLESS -I../include`

| Case | Iters | Total (ms) | Per-iter (ms) | Allocs | Leaked Allocs | Leaked Bytes | Peak Live (KiB) | Peak RSS (MiB) | Notes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| board_ops | 10000 | 26.251 | 0.003 | 700000 | 470000 | 11280000 | 11016.3 | 39.14 | ok |
| minimax_k9_cold | 1 | 1749.917 | 1749.917 | 29876759 | 17053440 | 847248156 | 927573.0 | 1921.62 | score=0 move=(3,3) |
| minimax_k9_warm | 0 | n/a | n/a | n/a | n/a | n/a | n/a | 1921.53 | skipped (cold leaked >100 MiB; no cache) |
| minimax_k8 | 1 | 187.345 | 187.345 | 3329522 | 1904720 | 94375680 | 103295.1 | 217.27 | score=0 move=(2,2) |
| minimax_k5 | 10 | 4.564 | 0.456 | 103570 | 61300 | 2914200 | 2879.0 | 9.61 | score=3 move=(3,1) |
| naive_turn | 1 | 1000.106 | 1000.106 | 6 | 4 | 96 | 0.1 | 3.41 | headless listener detached |

All deterministic counts (`Allocs`, `Leaked Allocs`, `Leaked Bytes`, and `Peak Live (KiB)`) matched identically on local ARM64 (GCC 14.2) and CI x86_64 (GCC 15).
