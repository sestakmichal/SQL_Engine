# Benchmarks

Status: preliminary

## Environment

| | |
|---|---|
| Date | 2026-12-08 |
| CPU | Intel Core i7-14700K |
| Logical CPUs | 28 (as reported by WSL2) |
| Cache (as reported by `lscpu`) | L1d 48 KiB per core, L2 28 MiB total, L3 33 MiB shared |
| RAM | 15 GiB available to WSL2 |
| OS | Windows + WSL2, kernel 6.6.87.2-microsoft-standard-WSL2 |
| Compiler | g++ 15.2.0 (Ubuntu 15.2.0-16ubuntu1) |
| Flags | `-O3 -DNDEBUG -std=c++17` (release preset, no sanitizers, no `-march=native`) |
| Benchmark library | Google Benchmark v1.8.3 |

## Method

- Build: `cmake --preset release && cmake --build --preset release`; run `./build/release/bench/bench_scan`.
- Data: `bench/data_gen.hpp`, seed 42. Price uniform in [0, 1000], quantity uniform in [1, 10]. The same generated rows fill both layouts.
- Layouts: the row store is an array of 32-byte rows (four `int64`). The column store is one contiguous `int64` array per column.
- Timed: only the query loop. Data generation happens before timing, and a one-time check confirms both layouts return the same `SUM(price)`.
- GiB/s counts bytes traversed: 32 per row for the row store, 8 for the column store (16 for Q2).

## Results

### Q1: `SUM(price)`

| Rows | Row store | Column store | Speedup | Row GiB/s | Col GiB/s |
|---|---|---|---|---|---|
| 10,000 | 3.57 µs | 1.49 µs | 2.4x | 83.6 | 50.0 |
| 1,000,000 | 2.17 ms | 0.69 ms | 3.1x | 13.7 | 10.8 |
| 10,000,000 | 21.2 ms | 7.38 ms | 2.9x | 14.1 | 10.1 |

### Q2: `SUM(price * qty)`

| Rows | Row store | Column store | Speedup | Row GiB/s | Col GiB/s |
|---|---|---|---|---|---|
| 10,000 | 4.92 µs | 4.02 µs | 1.2x | 60.5 | 37.1 |
| 1,000,000 | 2.74 ms | 1.33 ms | 2.1x | 10.9 | 11.2 |
| 10,000,000 | 28.2 ms | 13.0 ms | 2.2x | 10.6 | 11.5 |

### Q3: fetch 100,000 whole rows at random positions (lower is better)

| Rows | Row store | Column store | Winner | Per row (row / col) |
|---|---|---|---|---|
| 1,000,000 | 1.42 ms | 4.13 ms | row store, 2.9x | 14 ns / 41 ns |
| 10,000,000 | 2.98 ms | 8.60 ms | row store, 2.9x | 30 ns / 86 ns |

## Analysis

- **Scans favor the column store.** `SUM(price)` reads 8 bytes per row instead of 32, and is about 3x faster at 1M and 10M rows. At 10M rows both layouts stream data at roughly 10-14 GiB/s, which suggests the scan is limited by memory bandwidth.
- **More columns narrow the gap.** `SUM(price * qty)` reads 16 bytes per row, so the best case is about 2x. The measured 2.1-2.2x matches.
- **Row fetches favor the row store.** One row is one contiguous read, while the column store touches four arrays, which costs about 3x more.

## Caveats

- Single run per benchmark, so variance is unknown.
- Measured under WSL2 on a hybrid-core CPU, with Discord and a browser open.
- Uniform random data only.


## Change log

| Date | Change |
|---|---|
| <fill in> | First recorded results (Phase 1 baseline) |