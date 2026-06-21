#pragma once

#include <cstring>
#include <random>
#include <stdexcept>

#include "src/table.h"
#include "src/types.h"

namespace chaosdb {

class Generator {
 public:
  explicit Generator(int64_t seed, const Schema &schema) : rnd_(seed), schema_(schema) {}

  std::vector<Value> GenerateRow() {
    std::vector<Value> result;
    result.reserve(schema_.size());

    for (const auto &[_, type] : schema_) {
      result.emplace_back(GenerateValue(type));
    }

    return result;
  }

  Value GenerateValue(Type type) {
    switch (type) {
      case Type::kInt64:
        return GenerateInt64();
      case Type::kString:
        return GenerateString();
      default:
        throw std::runtime_error(__PRETTY_FUNCTION__);
    }
  }

 private:
  std::string GenerateString() {
    std::string str;
    const int length = static_cast<int>((rnd_() % 40) + 1);
    str.reserve(static_cast<std::size_t>(length));
    for (int i = 0; i < length; ++i) {
      char symbol = (rnd_() % 26) + 'a';
      str += symbol;
    }

    return str;
  }

  int64_t GenerateInt64() {
    uint64_t value = rnd_() % 1'000'000;

    int64_t result;
    std::memcpy(&result, &value, sizeof(value));

    return result;
  }

  std::mt19937_64 rnd_;
  const Schema schema_;
};

}  // namespace chaosdb
