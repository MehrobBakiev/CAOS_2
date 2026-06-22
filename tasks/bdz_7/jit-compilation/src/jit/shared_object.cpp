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

std::string Q(const std::string &s) {
  std::string r = "'";
  for (char c : s) {
    if (c == '\'') {
      r += "'\\''";
    } else {
      r += c;
    }
  }
  r += "'";
  return r;
}

std::string S(const std::string &s) {
  if (s.empty()) {
    return "";
  }
  if (s.rfind("-std=", 0) == 0) {
    return s;
  }
  return "-std=" + s;
}

std::string O(const std::string &s) {
  if (s.empty()) {
    return "";
  }
  if (s[0] == '-') {
    return s;
  }
  return "-" + s;
}

}  // namespace

SharedObjectBuilder::SharedObjectBuilder(std::string compiler, std::string cxx_standard, std::string optimization_flag)
    : compiler_(std::move(compiler)),
      cxx_standard_(std::move(cxx_standard)),
      optimization_flag_(std::move(optimization_flag)) {}

std::filesystem::path SharedObjectBuilder::Build(std::string source) const {
  const std::filesystem::path build_dir = MakeBuildDirectory();

  const std::filesystem::path library_path = build_dir / "query.so";
  const std::filesystem::path source_path = build_dir / "query.cpp";

  std::ofstream f(source_path);
  if (!f) {
    throw std::runtime_error("failed to open source file");
  }

  f << source;
  f.close();

  if (!f) {
    throw std::runtime_error("failed to write source file");
  }

  std::ostringstream c;
  c << compiler_;

  const std::string st = S(cxx_standard_);
  const std::string op = O(optimization_flag_);

  if (!st.empty()) {
    c << " " << st;
  }
  if (!op.empty()) {
    c << " " << op;
  }

  c << " -fPIC -shared " << Q(source_path.string()) << " -o " << Q(library_path.string());

  const int r = std::system(c.str().c_str());
  if (r != 0) {
    throw std::runtime_error("failed to build shared object: " + c.str());
  }

  return library_path;
}

DynamicLibrary::DynamicLibrary(const std::filesystem::path &path) {
  const std::string p = path.string();
  handle_ = dlopen(p.c_str(), RTLD_NOW | RTLD_LOCAL);

  if (handle_ == nullptr) {
    const char *e = dlerror();
    throw std::runtime_error(e == nullptr ? "dlopen failed" : e);
  }
}

DynamicLibrary::~DynamicLibrary() { Close(); }

void *DynamicLibrary::GetSymbol(const char *name) const {
  if (handle_ == nullptr) {
    throw std::runtime_error("library is not loaded");
  }

  dlerror();
  void *s = dlsym(handle_, name);
  const char *e = dlerror();

  if (e != nullptr) {
    throw std::runtime_error(e);
  }

  return s;
}

void DynamicLibrary::Close() noexcept {
  if (handle_ != nullptr) {
    dlclose(handle_);
    handle_ = nullptr;
  }
}

}  // namespace chaosdb