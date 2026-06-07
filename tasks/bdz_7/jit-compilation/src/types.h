#pragma once

#include <string>
#include <vector>

namespace chaosdb {

enum class Type { kInt64, kString, kBool };

struct Field {
  std::string name;
  Type type;
};

using Schema = std::vector<Field>;

}  // namespace chaosdb
