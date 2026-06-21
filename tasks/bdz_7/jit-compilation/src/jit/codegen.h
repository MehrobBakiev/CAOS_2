#pragma once

#include <string>

#include "src/query_plan.h"

namespace chaosdb {

class SourceGenerator {
 public:
  std::string Generate(const QueryPlan &query) const;
};

}  // namespace chaosdb
