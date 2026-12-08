#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <numeric>
#include <random>
#include <storage/column.hpp>
#include <storage/row.hpp>
#include <string>
#include <vector>

namespace sql_engine::gen {

// scrambles a number so nearby seeds/streams give unrelated generators
inline std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

// One generator per seed, stream
// adding a column never changes the values of existing ones
// results are identical on every compiler and platform
class Rng {
   public:
    Rng(std::uint64_t seed, std::uint64_t stream) : eng_(splitmix64(seed ^ splitmix64(stream))) {}

    std::uint64_t next() { return eng_(); }

    // Uniform integer in [lo, hi]. The modulo bias is negligible for test data
    std::int64_t uniform(std::int64_t lo, std::int64_t hi) {
        const std::uint64_t span =
            static_cast<std::uint64_t>(hi) - static_cast<std::uint64_t>(lo) + 1;
        if (span == 0) return static_cast<std::int64_t>(next());  // full 64-bit range
        return static_cast<std::int64_t>(static_cast<std::uint64_t>(lo) + next() % span);
    }

    // Uniform double in [0, 1).
    double unit() { return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0); }

   private:
    std::mt19937_64 eng_;
};

// column generators

// Uniform random values in [lo, hi]
inline std::vector<std::int64_t> uniform(std::size_t n, std::int64_t lo, std::int64_t hi,
                                         std::uint64_t seed, std::uint64_t stream = 0) {
    Rng rng(seed, stream);
    std::vector<std::int64_t> v;
    v.reserve(n);
    for (std::size_t i = 0; i < n; ++i) v.push_back(rng.uniform(lo, hi));

    return v;
}

// distinct, already sorted => start, start+1, start+2, ...
inline std::vector<std::int64_t> sequential(std::size_t n, std::int64_t start = 0) {
    std::vector<std::int64_t> v(n);
    std::iota(v.begin(), v.end(), start);

    return v;
}

// Low cardinality: region, status codes. Values drawn uniformly from {0, ..., k-1}
inline std::vector<std::int64_t> low_cardinality(std::size_t n, std::size_t k, std::uint64_t seed,
                                                 std::uint64_t stream = 0) {
    return uniform(n, 0, static_cast<std::int64_t>(k) - 1, seed, stream);
}

// High cardinality: every value distinct, unsorted. A random permutation of 0..n-1
inline std::vector<std::int64_t> shuffled_unique(std::size_t n, std::uint64_t seed,
                                                 std::uint64_t stream = 0) {
    std::vector<std::int64_t> v = sequential(n);
    Rng rng(seed, stream);

    // Fisher-Yates
    for (std::size_t i = n; i > 1; --i) {
        const auto j = static_cast<std::size_t>(rng.uniform(0, static_cast<std::int64_t>(i) - 1));
        std::swap(v[i - 1], v[j]);
    }

    return v;
}

// Skewed values in {0, ..., k-1}: value i appears with weight 1/(i+1)^s
// s around 1.0 gives a handful of very common values and a long tail
inline std::vector<std::int64_t> zipf(std::size_t n, std::size_t k, double s, std::uint64_t seed,
                                      std::uint64_t stream = 0) {
    std::vector<double> cumulative(k);
    double total = 0.0;
    for (std::size_t i = 0; i < k; ++i) {
        total += 1.0 / std::pow(static_cast<double>(i + 1), s);
        cumulative[i] = total;
    }
    for (double& c : cumulative) c /= total;

    Rng rng(seed, stream);
    std::vector<std::int64_t> v;
    v.reserve(n);

    for (std::size_t i = 0; i < n; ++i) {
        const double u = rng.unit();
        auto it = std::lower_bound(cumulative.begin(), cumulative.end(), u);
        const std::size_t idx =
            (it == cumulative.end()) ? k - 1 : static_cast<std::size_t>(it - cumulative.begin());
        v.push_back(static_cast<std::int64_t>(idx));
    }

    return v;
}

// Makes n sorted values where each value repeats several times in a row
// Example: 0 0 0 2 2 3 3 3 3 ...
// Each repeat group has between min_run and max_run values (needs 1 <= min_run <= max_run)
inline std::vector<std::int64_t> sorted_runs(std::size_t n, std::int64_t min_run,
                                             std::int64_t max_run, std::uint64_t seed,
                                             std::uint64_t stream = 0) {
    Rng rng(seed, stream);
    std::vector<std::int64_t> v;
    v.reserve(n);
    std::int64_t value = 0;

    while (v.size() < n) {
        const auto len = static_cast<std::size_t>(rng.uniform(min_run, max_run));
        const std::size_t take = std::min(len, n - v.size());
        v.insert(v.end(), take, value);
        value += rng.uniform(1, 3);  // always increases, so runs stay distinct
    }

    return v;
}

// Validity flags for null support: 1 = value, 0 = null
// Each row is null with probability p_null
inline std::vector<std::uint8_t> validity(std::size_t n, double p_null, std::uint64_t seed,
                                          std::uint64_t stream = 0) {
    Rng rng(seed, stream);
    std::vector<std::uint8_t> v;
    v.reserve(n);
    for (std::size_t i = 0; i < n; ++i) v.push_back(rng.unit() >= p_null ? 1 : 0);

    return v;
}

// orders-style table

struct GenConfig {
    std::size_t rows = 1'000'000;
    std::uint64_t seed = 42;
    std::int64_t price_lo = 0;
    std::int64_t price_hi = 1000;
    std::int64_t qty_lo = 1;
    std::int64_t qty_hi = 10;
    std::size_t region_count = 50;
};

// Same config always gives the same rows.
// in memory!!! => at 100M rows that is several GB
inline std::vector<Row> generate_rows(const GenConfig& cfg) {
    const auto id = sequential(cfg.rows);
    const auto price = uniform(cfg.rows, cfg.price_lo, cfg.price_hi, cfg.seed, 1);
    const auto qty = uniform(cfg.rows, cfg.qty_lo, cfg.qty_hi, cfg.seed, 2);
    const auto region = low_cardinality(cfg.rows, cfg.region_count, cfg.seed, 3);

    std::vector<Row> rows;
    rows.reserve(cfg.rows);
    for (std::size_t i = 0; i < cfg.rows; ++i) {
        rows.push_back(Row{id[i], price[i], qty[i], region[i]});
    }

    return rows;
}

// Copy a generated vector into a Column.
template <typename T>
Column<T> to_column(const std::vector<T>& values) {
    Column<T> c;
    c.reserve(values.size());
    for (const T& v : values) c.append(v);
    return c;
}

// Export so SQLite and DuckDB
inline bool write_csv(const std::string& path, const std::vector<Row>& rows) {
    std::ofstream out(path);
    if (!out) return false;
    out << "id,price,qty,region\n";
    for (const Row& r : rows) {
        out << r.id << ',' << r.price << ',' << r.qty << ',' << r.region << '\n';
    }
    return static_cast<bool>(out);
}

}  // namespace sql_engine::gen
