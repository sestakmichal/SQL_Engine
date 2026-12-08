# Architecture

SQL_Engine is an in-memory column-store engine in C++17.

## Layout

- `include/storage/`: the data structures (`Column<T>`, `Row`/`RowStore`, `Table`)
- `src/`: the library target (`sql_engine_lib`) and the command-line program
- `tests/`: Catch2 tests
- `bench/`: Google Benchmark programs and the data generator

## How the pieces relate

- `Column<T>` holds one contiguous array of values.
- `Table` owns one `Column` per field.
- `RowStore` is the row-layout baseline, used only for comparison.
- Tests and benchmarks use the library but never the other way round.

## Planned

Compression and query operators for now 