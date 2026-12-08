#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <sql_engine/column.hpp>

using sql_engine::Column;

TEST_CASE("empty column") {
    Column<std::int64_t> c;
    REQUIRE(c.size() == 0);
    REQUIRE(c.sum() == 0);
    REQUIRE(c.count_greater(0) == 0);
}

TEST_CASE("append and sum") {
    Column<std::int64_t> c;
    c.append(1);
    c.append(2);
    c.append(3);
    REQUIRE(c.size() == 3);
    REQUIRE(c[1] == 2);
    REQUIRE(c.sum() == 6);
}

TEST_CASE("count_greater is strict") {
    Column<int> c;
    for (int v : {1, 5, 5, 9}) c.append(v);
    REQUIRE(c.count_greater(5) == 1);
    REQUIRE(c.count_greater(4) == 3);
}

TEST_CASE("doubles work as well") {
    Column<double> c;
    c.append(0.5);
    c.append(0.25);
    REQUIRE(c.sum() == 0.75);
}