#include "src/jit/codegen.h"

#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <type_traits>

namespace chaosdb {

std::string SourceGenerator::Generate(const QueryPlan &query) const {
  (void)query;
  throw std::runtime_error("not implemented");
}

}  // namespace chaosdb
