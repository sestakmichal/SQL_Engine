#include <catch2/catch_test_macros.hpp>
#include <random>
#include <sql_engine/column.hpp>
#include <sql_engine/row.hpp>

using sql_engine::Column;
using sql_engine::Row;
using sql_engine::RowStore;

TEST_CASE("row and column equal with random data") {
    std::mt19937_64 rng(42);
    std::uniform_int_distribution<std::int64_t> price(0, 1000);

    RowStore rs;
    Column<std::int64_t> col_price;

    for (std::int64_t i = 0; i < 10'000; ++i) {
        Row r{i, price(rng), 1, i % 5};
        rs.append(r);
        col_price.append(r.price);
    }

    REQUIRE(rs.sum_price() == col_price.sum());
    REQUIRE(rs.count_price_greater(500) == col_price.count_greater(500));
}