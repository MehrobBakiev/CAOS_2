#include "src/jit/shared_object.h"

#include <dlfcn.h>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace chaosdb {
namespace {

std::filesystem::path MakeBuildDirectory() {
  const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
  std::filesystem::path dir = std::filesystem::temp_directory_path() / ("chaosdb-jit-" + std::to_string(now));
  std::filesystem::create_directories(dir);
  return dir;
}

}  // namespace

SharedObjectBuilder::SharedObjectBuilder(std::string compiler, std::string cxx_standard, std::string optimization_flag)
    : compiler_(std::move(compiler)),
      cxx_standard_(std::move(cxx_standard)),
      optimization_flag_(std::move(optimization_flag)) {}

std::filesystem::path SharedObjectBuilder::Build(std::string source) const {
  (void)source;
  const std::filesystem::path build_dir = MakeBuildDirectory();

  const std::filesystem::path object_path = build_dir / "query.o";
  const std::filesystem::path library_path = build_dir / "query.so";
  const std::filesystem::path source_path = build_dir / "query.cpp";

  throw std::runtime_error("not implemented");
  // return library_path;
}

DynamicLibrary::DynamicLibrary(const std::filesystem::path &path) {
  (void)path;
  throw std::runtime_error("not implemented");
}

DynamicLibrary::~DynamicLibrary() { Close(); }

void *DynamicLibrary::GetSymbol(const char *name) const {
  (void)name;
  // TODO: your code goes here
  throw std::runtime_error("not implemented");
}

void DynamicLibrary::Close() noexcept {
  // TODO: your code goes here
}

}  // namespace chaosdb
