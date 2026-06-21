#include "src/jit/jit.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

namespace chaosdb {
namespace {

// maybe you will use different name for entry point
constexpr const char *kEntryPoint = "chaosdb_execute_query";

using EntryPoint = int64_t (*)(const Table *);

class JitQuery final : public ICompiledQuery {
 public:
  JitQuery(std::shared_ptr<DynamicLibrary> library, EntryPoint entry_point)
      : library_(std::move(library)), entry_point_(entry_point) {}

  Table Execute(const Table &table) const override { return Table{Row{entry_point_(&table)}}; }

 private:
  std::shared_ptr<DynamicLibrary> library_;
  EntryPoint entry_point_;
};

EntryPoint LoadEntryPoint(const DynamicLibrary &library) {
  void *symbol = library.GetSymbol(kEntryPoint);
  return reinterpret_cast<EntryPoint>(symbol);
}

}  // namespace

JitCompiler::JitCompiler(std::string optimization_level, std::string compiler, std::string cxx_standard)
    : object_builder_(std::move(compiler), std::move(cxx_standard), std::move(optimization_level)) {}

std::unique_ptr<ICompiledQuery> JitCompiler::Compile(const QueryPlan &query) const {
  const std::string source = source_generator_.Generate(query);
  const std::filesystem::path library_path = object_builder_.Build(source);
  auto library = std::make_shared<DynamicLibrary>(library_path);
  EntryPoint entry_point = LoadEntryPoint(*library);

  return std::make_unique<JitQuery>(library, entry_point);
}

}  // namespace chaosdb
