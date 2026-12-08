#pragma once
#include <cstddef>
#include <vector>

namespace sql_engine {

template <typename T>
class Column {
   public:
    void append(T value) { data_.push_back(value); }
    void reserve(std::size_t n) { data_.reserve(n); }

    std::size_t size() const { return data_.size(); }
    const T& operator[](std::size_t i) const { return data_[i]; }

    T sum() const {
        T total{};
        for (const T& value : data_) total += value;
        return total;
    }

    std::size_t count_greater(T threshold) const {
        std::size_t count = 0;
        for (const T& value : data_) count += (value > threshold);
        return count;
    }

   private:
    std::vector<T> data_;
};

}  // namespace sql_engine
