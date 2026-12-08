#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <random>
#include <sql_engine/row.hpp>
#include <sql_engine/table.hpp>

using sql_engine::Row;
using sql_engine::RowStore;
using sql_engine::Table;

namespace {

void require_rows_equal(const Row& a, const Row& b) {
    REQUIRE(a.id == b.id);
    REQUIRE(a.price == b.price);
    REQUIRE(a.qty == b.qty);
    REQUIRE(a.region == b.region);
}

}  // namespace

TEST_CASE("empty table") {
    Table t;
    REQUIRE(t.size() == 0);
    REQUIRE(t.price().sum() == 0);
}

TEST_CASE("append then get_row round-trips") {
    Table t;
    t.append_row({1, 10, 2, 0});
    t.append_row({2, 20, 1, 1});

    REQUIRE(t.size() == 2);
    require_rows_equal(t.get_row(0), Row{1, 10, 2, 0});
    require_rows_equal(t.get_row(1), Row{2, 20, 1, 1});
}

TEST_CASE("all columns stay the same length") {
    Table t;
    for (std::int64_t i = 0; i < 100; ++i) t.append_row({i, i * 2, 1, i % 5});

    REQUIRE(t.id().size() == 100);
    REQUIRE(t.price().size() == 100);
    REQUIRE(t.qty().size() == 100);
    REQUIRE(t.region().size() == 100);
    REQUIRE(t.size() == 100);
}

TEST_CASE("columns hold the right fields") {
    Table t;
    t.append_row({7, 70, 3, 2});

    REQUIRE(t.id()[0] == 7);
    REQUIRE(t.price()[0] == 70);
    REQUIRE(t.qty()[0] == 3);
    REQUIRE(t.region()[0] == 2);
}

TEST_CASE("reserve does not change size") {
    Table t;
    t.reserve(1000);
    REQUIRE(t.size() == 0);
    t.append_row({1, 1, 1, 1});
    REQUIRE(t.size() == 1);
}

TEST_CASE("negative and extreme values survive") {
    Table t;
    const std::int64_t lo = INT64_MIN;
    const std::int64_t hi = INT64_MAX;
    t.append_row({lo, -5, 0, hi});

    require_rows_equal(t.get_row(0), Row{lo, -5, 0, hi});
}

TEST_CASE("table and row equal with random data") {
    std::mt19937_64 rng(42);
    std::uniform_int_distribution<std::int64_t> price(0, 1000);

    Table table;
    RowStore rows;

    for (std::int64_t i = 0; i < 10'000; ++i) {
        Row r{i, price(rng), 1, i % 5};
        table.append_row(r);
        rows.append(r);
    }

    REQUIRE(table.size() == rows.size());
    REQUIRE(table.price().sum() == rows.sum_price());

    for (std::int64_t threshold : {-1, 0, 500, 1000, 1001}) {
        REQUIRE(table.price().count_greater(threshold) == rows.count_price_greater(threshold));
    }

    // every row reconstructs identically
    for (std::size_t i = 0; i < rows.size(); i += 97) {
        require_rows_equal(table.get_row(i), rows[i]);
    }
}