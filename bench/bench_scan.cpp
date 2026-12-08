#include <benchmark/benchmark.h>

#include <cstddef>
#include <cstdint>
#include <storage/column.hpp>
#include <storage/row.hpp>
#include <storage/table.hpp>

#include "data_gen.hpp"

using namespace sql_engine;

// Sizes: 10K fits in cache, 1M starts to spill, 10M is memory-bound.
// Bytes read per row: the row store scans whole 32-byte rows, the column store only 8 bytes.
constexpr std::int64_t kRowBytes = sizeof(Row);             // 32
constexpr std::int64_t kValueBytes = sizeof(std::int64_t);  // 8

namespace {

// One generated data set, used to fill BOTH layouts so they hold identical data.
struct Data {
    RowStore rows;
    Table table;
    explicit Data(std::size_t n) {
        gen::GenConfig cfg;
        cfg.rows = n;
        rows.reserve(n);
        table.reserve(n);
        for (const Row& r : gen::generate_rows(cfg)) {
            rows.append(r);
            table.append_row(r);
        }
    }
};

}  // namespace

// ---------- Query 1: SUM(price) ----------

static void BM_RowStore_SumPrice(benchmark::State& st) {
    const auto n = static_cast<std::size_t>(st.range(0));
    const Data d(n);
    if (d.rows.sum_price() != d.table.price().sum()) {  // one-time correctness check
        st.SkipWithError("row store and column store disagree");
        return;
    }
    for (auto _ : st) benchmark::DoNotOptimize(d.rows.sum_price());
    st.SetItemsProcessed(st.iterations() * st.range(0));
    st.SetBytesProcessed(st.iterations() * st.range(0) * kRowBytes);
}

static void BM_ColumnStore_SumPrice(benchmark::State& st) {
    const auto n = static_cast<std::size_t>(st.range(0));
    const Data d(n);
    for (auto _ : st) benchmark::DoNotOptimize(d.table.price().sum());
    st.SetItemsProcessed(st.iterations() * st.range(0));
    st.SetBytesProcessed(st.iterations() * st.range(0) * kValueBytes);
}

// ---------- Query 2: SUM(price * qty) touches two columns ----------

static void BM_RowStore_SumRevenue(benchmark::State& st) {
    const auto n = static_cast<std::size_t>(st.range(0));
    const Data d(n);
    for (auto _ : st) {
        std::int64_t total = 0;
        for (std::size_t i = 0; i < d.rows.size(); ++i) total += d.rows[i].price * d.rows[i].qty;
        benchmark::DoNotOptimize(total);
    }
    st.SetItemsProcessed(st.iterations() * st.range(0));
    st.SetBytesProcessed(st.iterations() * st.range(0) * kRowBytes);
}

static void BM_ColumnStore_SumRevenue(benchmark::State& st) {
    const auto n = static_cast<std::size_t>(st.range(0));
    const Data d(n);
    const auto& price = d.table.price();
    const auto& qty = d.table.qty();
    for (auto _ : st) {
        std::int64_t total = 0;
        for (std::size_t i = 0; i < price.size(); ++i) total += price[i] * qty[i];
        benchmark::DoNotOptimize(total);
    }
    st.SetItemsProcessed(st.iterations() * st.range(0));
    st.SetBytesProcessed(st.iterations() * st.range(0) * 2 * kValueBytes);
}

// ---------- Query 3: fetch whole rows at random positions (the row store should win) ----------

static void BM_RowStore_FetchRows(benchmark::State& st) {
    const auto n = static_cast<std::size_t>(st.range(0));
    const Data d(n);
    const auto idx = gen::uniform(100'000, 0, static_cast<std::int64_t>(n) - 1, 7);
    for (auto _ : st) {
        std::int64_t acc = 0;
        for (std::int64_t i : idx) {
            const Row& r = d.rows[static_cast<std::size_t>(i)];
            acc += r.id + r.price + r.qty + r.region;
        }
        benchmark::DoNotOptimize(acc);
    }
    st.SetItemsProcessed(st.iterations() * static_cast<std::int64_t>(idx.size()));
}

static void BM_ColumnStore_FetchRows(benchmark::State& st) {
    const auto n = static_cast<std::size_t>(st.range(0));
    const Data d(n);
    const auto idx = gen::uniform(100'000, 0, static_cast<std::int64_t>(n) - 1, 7);
    for (auto _ : st) {
        std::int64_t acc = 0;
        for (std::int64_t i : idx) {
            const Row r = d.table.get_row(static_cast<std::size_t>(i));
            acc += r.id + r.price + r.qty + r.region;
        }
        benchmark::DoNotOptimize(acc);
    }
    st.SetItemsProcessed(st.iterations() * static_cast<std::int64_t>(idx.size()));
}

BENCHMARK(BM_RowStore_SumPrice)->Arg(10'000)->Arg(1'000'000)->Arg(10'000'000);
BENCHMARK(BM_ColumnStore_SumPrice)->Arg(10'000)->Arg(1'000'000)->Arg(10'000'000);
BENCHMARK(BM_RowStore_SumRevenue)->Arg(10'000)->Arg(1'000'000)->Arg(10'000'000);
BENCHMARK(BM_ColumnStore_SumRevenue)->Arg(10'000)->Arg(1'000'000)->Arg(10'000'000);
BENCHMARK(BM_RowStore_FetchRows)->Arg(1'000'000)->Arg(10'000'000);
BENCHMARK(BM_ColumnStore_FetchRows)->Arg(1'000'000)->Arg(10'000'000);