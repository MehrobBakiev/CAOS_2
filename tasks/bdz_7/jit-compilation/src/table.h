#pragma once

#include <cstdint>
#include <iostream>
#include <string>
#include <variant>
#include <vector>

namespace chaosdb {

using Value = std::variant<int64_t, std::string, bool>;
using Row = std::vector<Value>;
using Table = std::vector<Row>;

inline int64_t AsInt64(const Value &value) { return std::get<int64_t>(value); }
inline bool AsBool(const Value &value) { return std::get<bool>(value); }

inline std::ostream &operator<<(std::ostream &os, const Value &value) {
  return std::visit([&](const auto &elem) -> std::ostream & { return os << elem; }, value);
}

inline std::ostream &operator<<(std::ostream &os, const Row &row) {
  os << "[";
  bool first = true;
  for (const auto &val : row) {
    if (!first) {
      os << ", ";
    }
    first = false;
    os << val;
  }
  return os << "]";
}

using ColumnId = std::size_t;

}  // namespace chaosdb
