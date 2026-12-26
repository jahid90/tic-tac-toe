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

## PR #2 (`Board` inline storage, `constexpr` win lines, value iterators & `Board` leak gate)

- Commit measured: `302fbd918daa14b8f3fe845e89bdcd8d91268401`
- CI run: [C/C++ CI #51909540233](https://github.com/jahid90/tic-tac-toe/actions/runs/51909540233)
- Runner: `ubuntu-latest` (`ubuntu-26.04`, image version `20261214.36.1`, GCC 15)
- Gates enforced: `check-board-leaks` (`0` allocs, `0` leaks on `board_ops`) and `test-board-asan` (headless `--board-only` under ASan/LSan, zero leaks)

| Case | Iters | Total (ms) | Per-iter (ms) | Allocs | Leaked Allocs | Leaked Bytes | Peak Live (KiB) | Peak RSS (MiB) | Notes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| board_ops | 10000 | 1.600 | 0.000 | 0 | 0 | 0 | 0.0 | 3.27 | ok |
| minimax_k9_cold | 1 | 370.219 | 370.219 | 2959229 | 986409 | 142042896 | 238896.0 | 379.50 | score=0 move=(3,3) |
| minimax_k9_warm | 0 | n/a | n/a | n/a | n/a | n/a | n/a | 379.61 | skipped (cold leaked >100 MiB; no cache) |
| minimax_k8 | 1 | 41.440 | 41.440 | 328802 | 109600 | 15782400 | 26543.9 | 45.27 | score=0 move=(2,2) |
| minimax_k5 | 10 | 0.887 | 0.089 | 9770 | 3250 | 468000 | 490.1 | 4.16 | score=3 move=(3,1) |
| naive_turn | 1 | 1000.131 | 1000.131 | 2 | 0 | 0 | 0.0 | 3.36 | headless listener detached |

### Delta vs PR #1 Baseline (`ubuntu-26.04`)

- `board_ops` (10,000 iters): `26.251 ms` -> `1.600 ms` (**16.4× faster**), `700,000` allocs -> `0`, `470,000` leaked (`11,280,000 B`) -> `0`, RSS `39.14` -> `3.27 MiB` (**12.0× lower**).
- `minimax_k9_cold`: `1,749.917 ms` -> `370.219 ms` (**4.7× faster**), `29,876,759` allocs -> `2,959,229` (**10.1× fewer**), `17,053,440` leaked (`847,248,156 B`) -> `986,409` (`142,042,896 B`, **6.0× less leaked**), RSS `1,921.62` -> `379.50 MiB` (**5.1× lower**).
- `minimax_k8`: `187.345 ms` -> `41.440 ms` (**4.5× faster**), `1,904,720` leaked (`94,375,680 B`) -> `109,600` (`15,782,400 B`, **6.0× less leaked**), RSS `217.27` -> `45.27 MiB` (**4.8× lower**).
- `minimax_k5` (10 iters): `4.564 ms` -> `0.887 ms` (**5.1× faster**), `61,300` leaked (`2,914,200 B`) -> `3,250` (`468,000 B`, **6.2× less leaked**), RSS `9.61` -> `4.16 MiB` (**2.3× lower**).
- `naive_turn`: `1,000.106 ms` -> `1,000.131 ms` (still blocked on `sleep_for(1s)` until PR #5), `6` allocs -> `2`, `4` leaked (`96 B`) -> `0` (`0 B`).

Remaining `minimax_*` leaks (`986,409` `Board` objects × `144 B` = `142,042,896 B` on `k=9`) come from `Config::buildTree()`/`~Config()` and are removed in PR #3. All deterministic counts matched identically on local ARM64 (GCC 14.2) and CI x86_64 (GCC 15).
