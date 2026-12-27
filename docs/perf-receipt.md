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

## PR #3 (`UnbeatableStrategy` zero-alloc bitboard DFS & full zero-leak / ASan gate)

- Commit measured: `c25f5360c6d9841080838dfda81c6ae3ff420469`
- CI run: [C/C++ CI #51912824952](https://github.com/jahid90/tic-tac-toe/actions/runs/51912824952)
- Runner: `ubuntu-latest` (`ubuntu-26.04`, image version `20261214.36.1`, GCC 15)
- Gates enforced: `test-asan` (full test suite including `testMinimaxExhaustiveUnbeatable()` under ASan/LSan, zero leaks) and `check-leaks` (`--check-zero-leaks` across all 6 benchmark cases)

| Case | Iters | Total (ms) | Per-iter (ms) | Allocs | Leaked Allocs | Leaked Bytes | Peak Live (KiB) | Peak RSS (MiB) | Notes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| board_ops | 10000 | 0.947 | 0.000 | 0 | 0 | 0 | 0.0 | 3.28 | ok |
| minimax_k9_cold | 1 | 4.300 | 4.300 | 0 | 0 | 0 | 0.0 | 3.41 | score=0 move=(1,1) nodes=549946 |
| minimax_k9_warm | 1 | 4.147 | 4.147 | 0 | 0 | 0 | 0.0 | 3.41 | score=0 move=(1,1) nodes=549946 |
| minimax_k8 | 1 | 0.510 | 0.510 | 0 | 0 | 0 | 0.0 | 3.39 | score=0 move=(2,2) nodes=59705 |
| minimax_k5 | 10 | 0.013 | 0.001 | 0 | 0 | 0 | 0.0 | 3.39 | score=3 move=(2,1) nodes=238 |
| naive_turn | 1 | 1000.103 | 1000.103 | 2 | 0 | 0 | 0.0 | 3.40 | headless listener detached |

### Delta vs PR #2 and PR #1 Baseline (`ubuntu-26.04`)

- `minimax_k9_cold`: `370.219 ms` -> `4.300 ms` (**86.1× faster** vs PR #2; **407.0× faster** vs PR #1 `1,749.917 ms`), `2,959,229` allocs -> `0`, `986,409` leaked (`142,042,896 B`) -> `0` (`0 B`), RSS `379.50` -> `3.41 MiB` (**111.3× lower** vs PR #2; **563.5× lower** vs PR #1 `1,921.62 MiB`).
- `minimax_k9_warm`: now executes (no longer skipped), `4.147 ms`, `0` allocs, `0` leaks, `nodes=549946` (no caching yet; PR #4 adds alpha-beta + transposition cache).
- `minimax_k8`: `41.440 ms` -> `0.510 ms` (**81.3× faster** vs PR #2; **367.3× faster** vs PR #1 `187.345 ms`), `328,802` allocs -> `0`, `109,600` leaked (`15,782,400 B`) -> `0`, RSS `45.27` -> `3.39 MiB` (**13.4× lower** vs PR #2; **64.1× lower** vs PR #1 `217.27 MiB`).
- `minimax_k5` (10 iters): `0.887 ms` -> `0.013 ms` (**68.2× faster** vs PR #2; **351.1× faster** vs PR #1 `4.564 ms`), `9,770` allocs -> `0`, `3,250` leaked (`468,000 B`) -> `0`.
- `naive_turn`: `1,000.131 ms` -> `1,000.103 ms` (still blocked on `sleep_for(1s)` until PR #5), `2` allocs, `0` leaks.

All deterministic allocation, leak, and node counts matched identically on local ARM64 (GCC 14.2) and CI x86_64 (GCC 15).

## PR #4 (Alpha-beta pruning, move ordering & transposition cache)

- Commit measured: `3982e9f629520eaecb22d4c0e7a622178681418f`
- CI run: [C/C++ CI #51972881578](https://github.com/jahid90/tic-tac-toe/actions/runs/51972881578)
- Runner: `ubuntu-latest` (`ubuntu-26.04`, image version `20261214.36.1`, GCC 15)
- Gates enforced: `test-asan` (full suite + exhaustive warm/cold unbeatable checks under ASan/LSan, zero leaks) and `check-leaks` (zero leaks across all 6 cases)
- Cache footprint: pre-allocated `39,366` entries × `4 B` = `157,464 B` (`153.8 KiB`) per `UnbeatableStrategy` instance, `O(1)` generation-based `clearCache()`.

| Case | Iters | Total (ms) | Per-iter (ms) | Allocs | Leaked Allocs | Leaked Bytes | Peak Live (KiB) | Peak RSS (MiB) | Notes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| board_ops | 10000 | 0.859 | 0.000 | 0 | 0 | 0 | 0.0 | 3.42 | ok |
| minimax_k9_cold | 1 | 0.042 | 0.042 | 0 | 0 | 0 | 0.0 | 3.74 | score=0 move=(2,2) nodes=2159 |
| minimax_k9_warm | 1 | 0.000 | 0.000 | 0 | 0 | 0 | 0.0 | 3.79 | score=0 move=(2,2) nodes=1 |
| minimax_k8 | 1 | 0.016 | 0.016 | 0 | 0 | 0 | 0.0 | 3.79 | score=0 move=(2,2) nodes=749 |
| minimax_k5 | 10 | 0.006 | 0.001 | 0 | 0 | 0 | 0.0 | 3.79 | score=3 move=(3,1) nodes=56 |
| naive_turn | 1 | 1000.123 | 1000.123 | 2 | 0 | 0 | 0.0 | 3.54 | headless listener detached |

### Delta vs PR #3 and PR #1 Baseline (`ubuntu-26.04`)

- `minimax_k9_cold`: `4.300 ms` -> `0.042 ms` (**102.4× faster** vs PR #3; **41,664.7× faster** vs PR #1 `1,749.917 ms`), nodes `549,946` -> `2,159` (**254.7× fewer**), `0` allocs, `0` leaks.
- `minimax_k9_warm`: `4.147 ms` -> `0.000 ms` (<`0.001 ms`), nodes `549,946` -> `1`, `0` allocs, `0` leaks.
- `minimax_k8`: `0.510 ms` -> `0.016 ms` (**31.9× faster** vs PR #3; **11,709.1× faster** vs PR #1 `187.345 ms`), nodes `59,705` -> `749` (**79.7× fewer**), `0` allocs, `0` leaks.
- `minimax_k5` (10 cold iters): `0.013 ms` -> `0.006 ms` (**2.2× faster** vs PR #3; **760.7× faster** vs PR #1 `4.564 ms`), nodes `238` -> `56` (**4.25× fewer**), `0` allocs, `0` leaks.
- `naive_turn`: `1,000.123 ms` (still blocked on `sleep_for(1s)` until PR #5), `2` allocs, `0` leaks.
- Memory tradeoff: Peak RSS for `minimax_*` increased slightly (`3.41` -> `3.74–3.79 MiB`) due to the pre-allocated `153.8 KiB` transposition table (still >500× below PR #1 baseline `1,921.62 MiB`).

All deterministic allocation, leak, and node counts matched identically on local ARM64 (GCC 14.2) and CI x86_64 (GCC 15).

## PR #5 (`NaiveStrategy` non-blocking GUI timer & draw-check cleanup)

- Commit measured: `fd8eabc4b2ad7ffc046485f8dea5c6cad262533a`
- CI run: [C/C++ CI #52033660162](https://github.com/jahid90/tic-tac-toe/actions/runs/52033660162)
- Runner: `ubuntu-latest` (`ubuntu-26.04`, image version `20261214.36.1`, GCC 15)
- Gates enforced: `test-asan` (full suite including `testNaiveStrategyAndDelayedScheduling()` under ASan/LSan, zero leaks) and `check-leaks` (zero leaks across all 6 cases)

| Case | Iters | Total (ms) | Per-iter (ms) | Allocs | Leaked Allocs | Leaked Bytes | Peak Live (KiB) | Peak RSS (MiB) | Notes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| board_ops | 10000 | 1.196 | 0.000 | 0 | 0 | 0 | 0.0 | 3.41 | ok |
| minimax_k9_cold | 1 | 0.055 | 0.055 | 0 | 0 | 0 | 0.0 | 3.74 | score=0 move=(2,2) nodes=2159 |
| minimax_k9_warm | 1 | 0.000 | 0.000 | 0 | 0 | 0 | 0.0 | 3.74 | score=0 move=(2,2) nodes=1 |
| minimax_k8 | 1 | 0.024 | 0.024 | 0 | 0 | 0 | 0.0 | 3.78 | score=0 move=(2,2) nodes=749 |
| minimax_k5 | 10 | 0.008 | 0.001 | 0 | 0 | 0 | 0.0 | 3.79 | score=3 move=(3,1) nodes=56 |
| naive_turn | 1 | 0.004 | 0.004 | 2 | 0 | 0 | 0.0 | 3.48 | headless listener detached |

### Delta vs PR #4 and PR #1 Baseline (`ubuntu-26.04`)

- `naive_turn`: `1,000.123 ms` -> `0.004 ms` (eliminated blocking `std::this_thread::sleep_for(1s)` and duplicate `hasBlankCell()` scan; GUI keeps a non-blocking 1s single-shot `QTimer` with board input disabled during the wait and cancelled on `reset()`, `freezeView()`, re-schedule, and `~GuiView()`), `2` allocs, `0` leaks (vs `6` allocs / `4` leaked / `96 B` in PR #1).
- `GameController::playTurn()`: removed redundant second `hasWinner()` call on draw (`else if (!hasWinner())` -> `else`).
- `board_ops` and `minimax_*` deterministic counts unchanged (`0` allocs, `0` leaks, `2159` / `1` / `749` / `56` nodes); timing differences are minor runner noise.

All deterministic allocation, leak, and node counts matched identically on local ARM64 (GCC 14.2) and CI x86_64 (GCC 15).

## PR #6 (GUI pixmap cache, unused asset removal & parallel incremental release build)

- Commit measured: `231166e7fed714bdca2fa7590ba9ab11cc2f56ac`
- CI run: [C/C++ CI #52034904765](https://github.com/jahid90/tic-tac-toe/actions/runs/52034904765)
- Runner: `ubuntu-latest` (`ubuntu-26.04`, image version `20261214.36.1`, GCC 15)
- Gates enforced: Qt5 `Build`/`Test`, `test-asan`, and `check-leaks` (zero leaks across all 6 cases)

### Build, Binary & Asset Metrics (`ubuntu-26.04`)

- Clean `Build` step: `15 s` (PR #5 serial with `-g`) -> `5 s` (`clean_build_ms=4966`, **3.0× faster**).
- Incremental no-op rebuild (`./build.sh`): `15 ms`.
- Qt5 `Test` step: `14 s` (PR #5 serial with `-g`) -> `4 s` (**3.5× faster**).
- Total CI job duration: `64 s` (PR #5) -> `36 s`.
- Release binary (`gen/out/tictactoe`): `667,064 B` (`651.4 KiB`, no unconditional `-g`).
- Resource bundle (`gen/rcc/qrc_images.cpp`): `2,526,528 B` (`2.41 MiB`; removed unused `resources/images/x_n_o.png`, `89,849 B` / `87.7 KiB`).
- GUI paint path: `x`, `o`, and `blank` pixmaps are pre-scaled once to the polished cell contents size in `BoardActionsHelper::initPixmaps()`; `setScaledContents(true)` and the wasted `getIcon()` click lookup are removed.

### Runtime Benchmark Table (`ubuntu-26.04`)

| Case | Iters | Total (ms) | Per-iter (ms) | Allocs | Leaked Allocs | Leaked Bytes | Peak Live (KiB) | Peak RSS (MiB) | Notes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| board_ops | 10000 | 0.902 | 0.000 | 0 | 0 | 0 | 0.0 | 3.39 | ok |
| minimax_k9_cold | 1 | 0.038 | 0.038 | 0 | 0 | 0 | 0.0 | 3.79 | score=0 move=(2,2) nodes=2159 |
| minimax_k9_warm | 1 | 0.000 | 0.000 | 0 | 0 | 0 | 0.0 | 3.76 | score=0 move=(2,2) nodes=1 |
| minimax_k8 | 1 | 0.014 | 0.014 | 0 | 0 | 0 | 0.0 | 3.79 | score=0 move=(2,2) nodes=749 |
| minimax_k5 | 10 | 0.005 | 0.001 | 0 | 0 | 0 | 0.0 | 3.74 | score=3 move=(3,1) nodes=56 |
| naive_turn | 1 | 0.004 | 0.004 | 2 | 0 | 0 | 0.0 | 3.49 | headless listener detached |

## 6-PR Cumulative Summary (PR #1 Baseline -> PR #6 Final, `ubuntu-26.04`)

| Metric | PR #1 Baseline | PR #6 Final | Improvement |
| --- | ---: | ---: | --- |
| `board_ops` (10,000 iters) | `26.251 ms`, `700,000` allocs, `470,000` leaked (`11,280,000 B`), `39.14 MiB` RSS | `0.902 ms`, `0` allocs, `0` leaked, `3.39 MiB` RSS | **29.1× faster**, **0 allocs/leaks**, **11.5× lower RSS** |
| `minimax_k9_cold` | `1,749.917 ms`, `29,876,759` allocs, `17,053,440` leaked (`847,248,156 B`), `1,921.62 MiB` RSS | `0.038 ms`, `0` allocs, `0` leaked, `3.79 MiB` RSS (`2,159` nodes) | **46,050.4× faster**, **0 allocs/leaks**, **507.0× lower RSS** |
| `minimax_k9_warm` | skipped (cold leaked >100 MiB) | `0.000 ms` (<`0.001 ms`), `0` allocs, `0` leaked (`1` node) | Unblocked & O(1) warm hit |
| `minimax_k8` | `187.345 ms`, `3,329,522` allocs, `1,904,720` leaked (`94,375,680 B`) | `0.014 ms`, `0` allocs, `0` leaked (`749` nodes) | **13,381.8× faster**, **0 allocs/leaks** |
| `minimax_k5` (10 iters) | `4.564 ms`, `103,570` allocs, `61,300` leaked (`2,914,200 B`) | `0.005 ms`, `0` allocs, `0` leaked (`56` nodes) | **912.8× faster**, **0 allocs/leaks** |
| `naive_turn` (headless) | `1,000.106 ms`, `6` allocs, `4` leaked (`96 B`) | `0.004 ms`, `2` allocs, `0` leaked (non-blocking `QTimer` in GUI) | Non-blocking GUI, **0 leaks** |
| Clean Qt5 `Build` / `Test` (vs PR #5) | `15 s` / `14 s` (serial, `-g`) | `5 s` (`4,966 ms`) / `4 s` (parallel, release `-O2`; `15 ms` incremental) | **3.0× / 3.5× faster** |

All deterministic allocation, leak, and node counts matched identically on local ARM64 (GCC 14.2) and CI x86_64 (GCC 15).
