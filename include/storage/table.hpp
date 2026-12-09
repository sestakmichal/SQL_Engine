#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

#include "column.hpp"
#include "row.hpp"

namespace sql_engine {

class Table {
   public:
    void append_row(const Row& row) {
        id_.append(row.id);
        price_.append(row.price);
        qty_.append(row.qty);
        region_.append(row.region);
    }

    Row get_row(std::size_t i) const { return Row{id_[i], price_[i], qty_[i], region_[i]}; }

    void reserve(std::size_t n) {
        id_.reserve(n);
        price_.reserve(n);
        qty_.reserve(n);
        region_.reserve(n);
    }

    std::size_t size() const { return id_.size(); }

    const Column<std::int64_t>& id() const { return id_; }
    const Column<std::int64_t>& price() const { return price_; }
    const Column<std::int64_t>& qty() const { return qty_; }
    const Column<std::int64_t>& region() const { return region_; }

   private:
    Column<std::int64_t> id_;
    Column<std::int64_t> price_;
    Column<std::int64_t> qty_;
    Column<std::int64_t> region_;
};

}  // namespace sql_engine