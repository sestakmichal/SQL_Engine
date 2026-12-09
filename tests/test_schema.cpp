#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <optional>
#include <storage/column.hpp>
#include <storage/schema.hpp>

using sql_engine::Column;
using sql_engine::Schema;

TEST_CASE("empty schema") {
    Schema s("test_schema");

    REQUIRE(s.size() == 0);
    REQUIRE(s.name() == "test_schema");
}

TEST_CASE("empty schema lookups are safe") {
    const Schema s("empty");

    REQUIRE(s.has_column("anything") == false);
    REQUIRE(s.index_of("anything") == std::nullopt);
    REQUIRE(s.get_column("anything") == nullptr);
    REQUIRE(s.get_column_as<std::int64_t>("anything") == nullptr);
}

TEST_CASE("column_count matches size") {
    Schema s("test_schema");
    REQUIRE(s.column_count() == 0);
    REQUIRE(s.column_count() == s.size());

    Column<std::string> name_col("name");
    s.add_column(std::move(name_col));
    REQUIRE(s.column_count() == 1);
    REQUIRE(s.column_count() == s.size());
}

TEST_CASE("add column") {
    Schema s("test_schema");
    Column<std::int64_t> c("value");
    s.add_column(c);

    REQUIRE(s.size() == 1);
}

TEST_CASE("index_of a column by name") {
    Schema s("test_schema");
    Column<std::int64_t> c1("id");
    Column<std::int64_t> c2("value");
    s.add_column(c1);
    s.add_column(c2);

    REQUIRE(s.index_of("id") == 0);
    REQUIRE(s.index_of("value") == 1);
    REQUIRE(s.index_of("nonexistent") == std::nullopt);
}

TEST_CASE("schema has column true/false") {
    Schema s("test_schema");
    Column<std::int64_t> c("value");
    s.add_column(c);

    REQUIRE(s.has_column("value") == true);
    REQUIRE(s.has_column("id") == false);
}

TEST_CASE("get_column returns variant pointer or nullptr") {
    Schema s("test_schema");
    Column<std::int64_t> c("value");
    s.add_column(c);

    // Existing column returns a non-null pointer to the variant
    const auto* col_variant = s.get_column("value");
    REQUIRE(col_variant != nullptr);

    // Missing column returns nullptr
    REQUIRE(s.get_column("nonexistent") == nullptr);
}

TEST_CASE("get_column_as returns typed column or nullptr on mismatch") {
    Schema s("test_schema");
    Column<std::int64_t> c("value");
    c.append(1);
    c.append(2);
    c.append(3);
    s.add_column(std::move(c));

    // Matching type returns typed pointer with expected data
    const auto* typed_col = s.get_column_as<std::int64_t>("value");
    REQUIRE(typed_col != nullptr);
    REQUIRE(typed_col->size() == 3);
    REQUIRE((*typed_col)[1] == 2);
    REQUIRE(typed_col->sum() == 6);

    // Wrong type returns nullptr instead of throwing
    REQUIRE(s.get_column_as<double>("value") == nullptr);

    // Missing column returns nullptr
    REQUIRE(s.get_column_as<std::int64_t>("missing") == nullptr);
}

TEST_CASE("get_column_as supports all ColumnType alternatives") {
    Schema s("test_schema");

    Column<std::int32_t> int32_col("int32");
    int32_col.append(42);
    s.add_column(std::move(int32_col));

    Column<std::int64_t> int64_col("int64");
    int64_col.append(420);
    s.add_column(std::move(int64_col));

    Column<double> double_col("double");
    double_col.append(1.5);
    s.add_column(std::move(double_col));

    Column<std::string> str_col("string");
    str_col.append("row_1");
    s.add_column(std::move(str_col));

    const auto* got_int32 = s.get_column_as<std::int32_t>("int32");
    REQUIRE(got_int32 != nullptr);
    REQUIRE((*got_int32)[0] == 42);

    const auto* got_int64 = s.get_column_as<std::int64_t>("int64");
    REQUIRE(got_int64 != nullptr);
    REQUIRE((*got_int64)[0] == 420);

    const auto* got_double = s.get_column_as<double>("double");
    REQUIRE(got_double != nullptr);
    REQUIRE((*got_double)[0] == 1.5);

    const auto* got_str = s.get_column_as<std::string>("string");
    REQUIRE(got_str != nullptr);
    REQUIRE((*got_str)[0] == "row_1");
}