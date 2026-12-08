#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace sql_engine {

struct Row {
    std::int64_t id;
    std::int64_t price;
    std::int64_t qty;
    std::int64_t region;
};

static_assert(sizeof(Row) == 32, "Row must stay 32 bytes for the benchmark");

class RowStore {
   public:
    void append(const Row& row) { rows_.push_back(row); }
    void reserve(std::size_t n) { rows_.reserve(n); }

    std::size_t size() const { return rows_.size(); }
    const Row& operator[](std::size_t i) const { return rows_[i]; }

    std::int64_t sum_price() const {
        std::int64_t total = 0;
        for (const Row& row : rows_) total += row.price;
        return total;
    }

    std::size_t count_price_greater(std::int64_t threshold) const {
        std::size_t count = 0;
        for (const Row& row : rows_) count += (row.price > threshold);
        return count;
    }

   private:
    std::vector<Row> rows_;
};

}  // namespace sql_engine