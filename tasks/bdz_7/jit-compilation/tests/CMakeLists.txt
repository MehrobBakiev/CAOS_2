add_executable(benchmark benchmark.cpp)
target_link_libraries(benchmark PRIVATE chaosdb_core GTest::gtest_main)

add_executable(
  unit_tests
  interpreter_test.cpp
  jit_test.cpp
  codegen_test.cpp
  shared_object_test.cpp)
target_link_libraries(unit_tests PRIVATE chaosdb_core GTest::gtest_main)
