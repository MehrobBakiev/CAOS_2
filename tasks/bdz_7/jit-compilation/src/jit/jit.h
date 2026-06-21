#pragma once

#include <string>

#include "src/compiler.h"
#include "src/jit/codegen.h"
#include "src/jit/shared_object.h"

namespace chaosdb {

class JitCompiler final : public IQueryCompiler {
 public:
  explicit JitCompiler(std::string optimization_level, std::string compiler, std::string cxx_standard);

  std::unique_ptr<ICompiledQuery> Compile(const QueryPlan &query) const override;

 private:
  SourceGenerator source_generator_;
  SharedObjectBuilder object_builder_;
};

}  // namespace chaosdb
