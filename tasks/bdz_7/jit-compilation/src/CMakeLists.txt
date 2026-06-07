add_library(
  chaosdb_core
  interpreter/lambda_interpreter.cpp
  interpreter/tree_interpreter.cpp
  jit/codegen.cpp
  jit/jit.cpp
  jit/shared_object.cpp)
target_include_directories(chaosdb_core PUBLIC ${CMAKE_SOURCE_DIR})
target_link_libraries(chaosdb_core PUBLIC ${CMAKE_DL_LIBS})
