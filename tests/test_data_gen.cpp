#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <set>
#include <vector>

#include "data_gen.hpp"

namespace gen = sql_engine::gen;

TEST_CASE("same seed gives identical data and a different seeds") {
    const auto a = gen::uniform(1000, 0, 1000, 42);
    const auto b = gen::uniform(1000, 0, 1000, 42);
    const auto c = gen::uniform(1000, 0, 1000, 43);
    REQUIRE(a == b);
    REQUIRE(a != c);
}

TEST_CASE("different streams give different columns") {
    REQUIRE(gen::uniform(1000, 0, 1000, 42, 1) != gen::uniform(1000, 0, 1000, 42, 2));
}

TEST_CASE("uniform has the right size and stays in range") {
    const auto v = gen::uniform(10'000, -5, 5, 7);
    REQUIRE(v.size() == 10'000);
    REQUIRE(*std::min_element(v.begin(), v.end()) >= -5);
    REQUIRE(*std::max_element(v.begin(), v.end()) <= 5);
}

TEST_CASE("uniform with lo == hi is constant") {
    const auto v = gen::uniform(100, 3, 3, 1);
    REQUIRE(std::all_of(v.begin(), v.end(), [](std::int64_t x) { return x == 3; }));
}

TEST_CASE("sequential counts up from start") {
    const auto v = gen::sequential(5, 10);
    REQUIRE(v == std::vector<std::int64_t>{10, 11, 12, 13, 14});
    REQUIRE(gen::sequential(0).empty());
}

TEST_CASE("low cardinality uses exactly k distinct values in range") {
    const auto v = gen::low_cardinality(10'000, 20, 5);
    const std::set<std::int64_t> distinct(v.begin(), v.end());
    REQUIRE(distinct.size() == 20);
    REQUIRE(*distinct.begin() == 0);
    REQUIRE(*distinct.rbegin() == 19);
}

TEST_CASE("shuffled_unique is a permutation and is actually shuffled") {
    const auto v = gen::shuffled_unique(1000, 9);
    auto sorted = v;
    std::sort(sorted.begin(), sorted.end());
    REQUIRE(sorted == gen::sequential(1000));
    REQUIRE(v != gen::sequential(1000));
}

TEST_CASE("zipf is skewed and stays in range") {
    const std::size_t k = 100;
    const auto v = gen::zipf(100'000, k, 1.0, 11);
    std::vector<std::size_t> counts(k, 0);
    for (std::int64_t x : v) {
        REQUIRE(x >= 0);
        REQUIRE(x < static_cast<std::int64_t>(k));
        ++counts[static_cast<std::size_t>(x)];
    }
    // With s = 1 the first value is about 100x more likely than the last.
    REQUIRE(counts[0] > 10 * counts[k - 1]);
    REQUIRE(counts[0] > counts[1]);
}

TEST_CASE("sorted_runs is sorted, exact size, and respects run bounds") {
    const std::int64_t min_run = 5, max_run = 20;
    const auto v = gen::sorted_runs(10'000, min_run, max_run, 3);
    REQUIRE(v.size() == 10'000);
    REQUIRE(std::is_sorted(v.begin(), v.end()));

    // Measure run lengths. The last run may be truncated, so skip it.
    std::vector<std::int64_t> runs;
    std::int64_t len = 1;
    for (std::size_t i = 1; i < v.size(); ++i) {
        if (v[i] == v[i - 1]) {
            ++len;
        } else {
            runs.push_back(len);
            len = 1;
        }
    }
    REQUIRE(!runs.empty());
    for (std::int64_t r : runs) {
        REQUIRE(r >= min_run);
        REQUIRE(r <= max_run);
    }
}

TEST_CASE("validity null fraction is close to p") {
    const auto v = gen::validity(100'000, 0.1, 13);
    const auto nulls = static_cast<std::size_t>(std::count(v.begin(), v.end(), 0));
    REQUIRE(nulls > 9'000);
    REQUIRE(nulls < 11'000);
    REQUIRE(gen::validity(1000, 0.0, 1) == std::vector<std::uint8_t>(1000, 1));
}

TEST_CASE("generate_rows is deterministic, sized and in range") {
    gen::GenConfig cfg;
    cfg.rows = 5'000;
    cfg.seed = 99;

    const auto a = gen::generate_rows(cfg);
    const auto b = gen::generate_rows(cfg);
    REQUIRE(a.size() == 5'000);

    for (std::size_t i = 0; i < a.size(); ++i) {
        REQUIRE(a[i].id == static_cast<std::int64_t>(i));
        REQUIRE(a[i].price >= cfg.price_lo);
        REQUIRE(a[i].price <= cfg.price_hi);
        REQUIRE(a[i].qty >= cfg.qty_lo);
        REQUIRE(a[i].qty <= cfg.qty_hi);
        REQUIRE(a[i].region >= 0);
        REQUIRE(a[i].region < static_cast<std::int64_t>(cfg.region_count));
        REQUIRE(a[i].price == b[i].price);
        REQUIRE(a[i].region == b[i].region);
    }
}

TEST_CASE("to_column preserves values and order") {
    const auto v = gen::uniform(500, 0, 100, 2);
    const auto col = gen::to_column(v);
    REQUIRE(col.size() == v.size());
    for (std::size_t i = 0; i < v.size(); ++i) REQUIRE(col[i] == v[i]);
}