# SQL_Engine

![CI](https://github.com/sestakmichal/SQL_Engine/actions/workflows/ci.yml/badge.svg)

An in-memory, column-oriented SQL engine in C++17, built phase by phase to learn how analytical databases work.

## Why columns?

A column store keeps each column in one contiguous array, so a query that needs one field reads only that field. A row store reads whole rows. This project builds both and measures the difference.

| Query (10M rows) | Row store | Column store | Result |
|---                            |---      |---      |---                  |
| `SUM(price)`                  | 21.2 ms | 7.4 ms  | column ~2.9x faster |
| `SUM(price * qty)`            | 28.2 ms | 13.0 ms | column ~2.2x faster |
| 100K random whole-row fetches | 3.0 ms  | 8.6 ms  | row ~2.9x faster    |

Column layout wins on scans (fewer bytes read) and loses on whole-row lookups (four arrays touched instead of one). Preliminary single-run numbers on a Core i7-14700K under WSL2; full method, caveats and open questions are in [BENCHMARKS.md](BENCHMARKS.md).

## Status

**Phase 1 of 3**: column store core. Tables with typed columns and a row-store baseline exist; compression, query operators are planned.

## Build and run

Requires Linux or WSL2, CMake 3.21+, Ninja and a C++17 compiler (GCC or Clang).

```bash
cmake --preset debug && cmake --build --preset debug && ctest --preset debug   # build + tests (sanitizers on)
cmake --preset release && cmake --build --preset release                       # optimized build
./build/release/bench/bench_scan                                                # run the benchmarks
```

Dependencies (Catch2, Google Benchmark) are downloaded automatically by CMake.

## Project layout

```
include/storage/   Column<T>, Row/RowStore, Table
src/               library target and command-line program
tests/             Catch2 unit and equivalence tests
bench/             Google Benchmark programs and the data generator
```

## Roadmap

- [x] Phase 0: tooling, tests, CI, data generator, first benchmark
- [ ] Phase 1: column store core, typed columns, row-store baseline
- [ ] Phase 2: compression (dictionary, bit-packing, run-length)
- [ ] Phase 3: vectorized query execution

## Docs

- [BENCHMARKS.md](BENCHMARKS.md): results, method, caveats
- [ARCHITECTURE.md](ARCHITECTURE.md): how it fits together
- [DECISIONS.md](DECISIONS.md): why the design is the way it is

## License

MIT, see [LICENSE](LICENSE).