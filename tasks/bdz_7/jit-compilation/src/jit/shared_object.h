#pragma once

#include <filesystem>
#include <string>

namespace chaosdb {

class SharedObjectBuilder {
 public:
  SharedObjectBuilder(std::string compiler, std::string cxx_standard, std::string optimization_flag);

  std::filesystem::path Build(std::string source) const;

 private:
  std::string compiler_;
  std::string cxx_standard_;
  std::string optimization_flag_;
};

class DynamicLibrary {
 public:
  explicit DynamicLibrary(const std::filesystem::path &path);
  ~DynamicLibrary();

  DynamicLibrary(const DynamicLibrary &) = delete;
  DynamicLibrary &operator=(const DynamicLibrary &) = delete;

  DynamicLibrary(DynamicLibrary &&other) = delete;
  DynamicLibrary &operator=(DynamicLibrary &&other) = delete;

  void *GetSymbol(const char *name) const;

 private:
  void Close() noexcept;

  void *handle_ = nullptr;
};

}  // namespace chaosdb
