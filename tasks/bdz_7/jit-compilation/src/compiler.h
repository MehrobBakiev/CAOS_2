#pragma once

#include <memory>

#include "src/query_plan.h"
#include "src/table.h"

namespace chaosdb {

class ICompiledQuery {
 public:
  virtual ~ICompiledQuery() = default;

  virtual Table Execute(const Table &table) const = 0;
};

class IQueryCompiler {
 public:
  virtual ~IQueryCompiler() = default;

  virtual std::unique_ptr<ICompiledQuery> Compile(const QueryPlan &query) const = 0;
};

}  // namespace chaosdb
