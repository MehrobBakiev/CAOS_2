#pragma once

#include "src/compiler.h"

namespace chaosdb {

class LambdaInterpreter final : public IQueryCompiler {
 public:
  std::unique_ptr<ICompiledQuery> Compile(const QueryPlan &query) const override;
};

}  // namespace chaosdb
