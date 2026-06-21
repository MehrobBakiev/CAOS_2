#include "src/jit/shared_object.h"

#include <cstdint>
#include <filesystem>
#include <string>

#include "gtest/gtest.h"

namespace chaosdb {
namespace {

TEST(SharedObjectIntegrationTest, BuildsLoadsAndExecutesExternCSymbol) {
  const std::string source = R"cpp(
#include <cstdint>

    extern "C" int64_t foo(int64_t x) { return 2 * x + 3; }
  )cpp";

  const SharedObjectBuilder builder("clang++", "c++23", "-O2");
  const std::filesystem::path library_path = builder.Build(source);

  ASSERT_TRUE(std::filesystem::exists(library_path));

  DynamicLibrary library(library_path);
  using FooFunction = int64_t (*)(int64_t);
  FooFunction foo = reinterpret_cast<FooFunction>(library.GetSymbol("foo"));

  ASSERT_NE(foo, nullptr);
  EXPECT_EQ(foo(0), 3);
  EXPECT_EQ(foo(10), 23);
  EXPECT_EQ(foo(-4), -5);
}

}  // namespace
}  // namespace chaosdb
