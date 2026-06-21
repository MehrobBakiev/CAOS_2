#include "src/jit/jit.h"

#include <cstdint>
#include <memory>
#include <string>

#include "gtest/gtest.h"
#include "src/interpreter/lambda_interpreter.h"
#include "src/interpreter/tree_interpreter.h"
#include "src/query_plan.h"
#include "src/table.h"
#include "src/types.h"

namespace chaosdb {
namespace {

int64_t ExecuteAndExtractInt64(const IQueryCompiler &compiler, const QueryPlan &plan, const Table &table) {
  const std::unique_ptr<ICompiledQuery> compiled = compiler.Compile(plan);
  const Table result = compiled->Execute(table);
  EXPECT_EQ(result.size(), 1);
  EXPECT_EQ(result[0].size(), 1);
  return std::get<int64_t>(result.at(0).at(0));
}

void ExpectInterpretersAndJitMatch(const QueryPlan &plan, const Table &table) {
  const TreeInterpreter tree_interpreter;
  const LambdaInterpreter lambda_interpreter;
  const JitCompiler jit_o2("-O3", "clang++", "c++23");

  const int64_t tree_result = ExecuteAndExtractInt64(tree_interpreter, plan, table);
  const int64_t lambda_result = ExecuteAndExtractInt64(lambda_interpreter, plan, table);
  const int64_t jit_result = ExecuteAndExtractInt64(jit_o2, plan, table);

  EXPECT_EQ(lambda_result, tree_result);
  EXPECT_EQ(jit_result, tree_result);
}

QueryPlan MakeSumWithIntFilterPlan() {
  QueryPlan query;
  const ExprId a = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId b = query.AddColumnRef(ColumnId{1}, Type::kInt64);
  const ExprId c = query.AddColumnRef(ColumnId{2}, Type::kInt64);
  const ExprId sum = query.AddBinary(a, b, BinaryOperation::kAdd, Type::kInt64);
  const ExprId predicate = query.AddBinary(sum, c, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate = AggregateExpression{.input = sum, .operation = AggregatingOperation::kSum, .type = Type::kInt64};
  query.output = Field{.name = "sum", .type = Type::kInt64};
  return query;
}

QueryPlan MakeCountWithStringPredicatePlan() {
  QueryPlan query;
  const ExprId int_a = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId str_x = query.AddColumnRef(ColumnId{1}, Type::kString);
  const ExprId str_y = query.AddColumnRef(ColumnId{2}, Type::kString);
  const ExprId str_z = query.AddColumnRef(ColumnId{3}, Type::kString);
  const ExprId lhs = query.AddBinary(str_x, str_y, BinaryOperation::kAdd, Type::kString);
  const ExprId predicate = query.AddBinary(lhs, str_z, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate =
      AggregateExpression{.input = int_a, .operation = AggregatingOperation::kCount, .type = Type::kInt64};
  query.output = Field{.name = "count", .type = Type::kInt64};
  return query;
}

QueryPlan MakeSumWithoutFilterPlan() {
  QueryPlan query;
  const ExprId a = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId offset = query.AddLiteral(int64_t{10}, Type::kInt64);
  const ExprId shifted = query.AddBinary(a, offset, BinaryOperation::kAdd, Type::kInt64);

  query.aggregate =
      AggregateExpression{.input = shifted, .operation = AggregatingOperation::kSum, .type = Type::kInt64};
  query.output = Field{.name = "sum_shifted", .type = Type::kInt64};
  return query;
}

TEST(JitTest, MatchesInterpretersOnIntFilterAndSum) {
  const Table table{
      Row{int64_t{1}, int64_t{2}, int64_t{10}},
      Row{int64_t{5}, int64_t{6}, int64_t{7}},
      Row{int64_t{3}, int64_t{4}, int64_t{100}},
      Row{int64_t{10}, int64_t{2}, int64_t{8}},
  };

  ExpectInterpretersAndJitMatch(MakeSumWithIntFilterPlan(), table);
}

TEST(JitTest, MatchesInterpretersOnStringPredicateCount) {
  const Table table{
      Row{int64_t{1}, std::string{"ab"}, std::string{"c"}, std::string{"zz"}},
      Row{int64_t{2}, std::string{"x"}, std::string{"y"}, std::string{"ab"}},
      Row{int64_t{3}, std::string{"a"}, std::string{"a"}, std::string{"bb"}},
      Row{int64_t{4}, std::string{"b"}, std::string{"c"}, std::string{"bc"}},
  };

  ExpectInterpretersAndJitMatch(MakeCountWithStringPredicatePlan(), table);
}

TEST(JitTest, MatchesInterpretersWithoutFilter) {
  const Table table{
      Row{int64_t{0}},
      Row{int64_t{1}},
      Row{int64_t{10}},
      Row{int64_t{-3}},
  };

  ExpectInterpretersAndJitMatch(MakeSumWithoutFilterPlan(), table);
}

TEST(JitTest, MatchesReferenceAcrossAllOptimizationLevels) {
  const QueryPlan plan = MakeSumWithIntFilterPlan();
  const Table table{
      Row{int64_t{2}, int64_t{3}, int64_t{10}},
      Row{int64_t{7}, int64_t{8}, int64_t{1}},
      Row{int64_t{4}, int64_t{5}, int64_t{20}},
  };

  const TreeInterpreter tree_interpreter;
  const int64_t expected = ExecuteAndExtractInt64(tree_interpreter, plan, table);

  const JitCompiler jit_o0("-O0", "clang++", "c++23");
  const JitCompiler jit_o1("-O1", "clang++", "c++23");
  const JitCompiler jit_o2("-O2", "clang++", "c++23");
  const JitCompiler jit_o3("-O3", "clang++", "c++23");

  EXPECT_EQ(ExecuteAndExtractInt64(jit_o0, plan, table), expected);
  EXPECT_EQ(ExecuteAndExtractInt64(jit_o1, plan, table), expected);
  EXPECT_EQ(ExecuteAndExtractInt64(jit_o2, plan, table), expected);
  EXPECT_EQ(ExecuteAndExtractInt64(jit_o3, plan, table), expected);
}

}  // namespace
}  // namespace chaosdb
