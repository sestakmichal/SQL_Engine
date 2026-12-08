#include <catch2/catch_test_macros.hpp>
#include <sql_engine/row.hpp>

using sql_engine::Row;
using sql_engine::RowStore;

TEST_CASE("row store basics") {
    RowStore rs;
    REQUIRE(rs.size() == 0);
    REQUIRE(rs.sum_price() == 0);

    rs.append({1, 10, 2, 0});
    rs.append({2, 20, 1, 1});
    REQUIRE(rs.size() == 2);
    REQUIRE(rs.sum_price() == 30);
    REQUIRE(rs.count_price_greater(10) == 1);
}