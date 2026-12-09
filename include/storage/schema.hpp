#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "column.hpp"

namespace sql_engine {

using ColumnType =
    std::variant<Column<std::int32_t>, Column<std::int64_t>, Column<double>, Column<std::string>>;

class Schema {
   public:
    explicit Schema(std::string name) : name_(std::move(name)) {}

    const std::string& name() const { return name_; }
    std::size_t size() const { return columns_.size(); }
    std::size_t column_count() const { return size(); }

    void add_column(ColumnType col) { columns_.push_back(std::move(col)); }

    std::optional<std::size_t> index_of(std::string_view col_name) const {
        for (std::size_t i = 0; i < columns_.size(); ++i) {
            // `const auto& col` binds to whichever `Column<T>` is currently active
            // without copying the column's `std::vector` data
            // Trailing `-> const std::string&` forces return by reference instead of copying str
            const std::string& current_name = std::visit(
                [](const auto& col) -> const std::string& { return col.name(); }, columns_[i]);
            if (current_name == col_name) {
                return i;  // Found matching column at index `i`
            }
        }

        return std::nullopt;  // No column with `col_name` exists in this schema
    }

    bool has_column(std::string_view col_name) const { return index_of(col_name).has_value(); }

    // Looks up a column by name and returns a non-owning pointer to its variant,
    // or nullptr if no column with `col_name` exists
    const ColumnType* get_column(std::string_view col_name) const {
        const std::optional<std::size_t> idx = index_of(col_name);
        if (!idx.has_value()) {
            return nullptr;
        }
        return &columns_[*idx];
    }

    // get_column_type(std::string_view col_name) ?!?!

    // Looks up a column by name and unwraps it as `Column<T>`
    // Returns nullptr if `col_name` does not exist or holds a different type
    template <typename T>
    const Column<T>* get_column_as(std::string_view col_name) const {
        const ColumnType* col_variant = get_column(col_name);
        if (col_variant == nullptr) {
            return nullptr;
        }
        return std::get_if<Column<T>>(col_variant);
    }

   private:
    std::string name_;
    std::vector<ColumnType> columns_;
};

}  // namespace sql_engine