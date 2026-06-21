#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

#include "gtest/gtest.h"
#include "src/interpreter/lambda_interpreter.h"
#include "src/interpreter/tree_interpreter.h"
#include "src/query_plan.h"
#include "src/table.h"
#include "src/types.h"

namespace chaosdb {
namespace {

QueryPlan MakeSumWherePlan() {
  QueryPlan query;
  const ExprId x = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId y = query.AddColumnRef(ColumnId{1}, Type::kInt64);
  const ExprId z = query.AddColumnRef(ColumnId{2}, Type::kInt64);
  const ExprId sum = query.AddBinary(x, y, BinaryOperation::kAdd, Type::kInt64);
  const ExprId predicate = query.AddBinary(sum, z, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate = AggregateExpression{.input = sum, .operation = AggregatingOperation::kSum, .type = Type::kInt64};
  query.output = Field{.name = "result", .type = Type::kInt64};
  return query;
}

QueryPlan MakeStringCountPlan() {
  QueryPlan query;
  const ExprId name = query.AddColumnRef(ColumnId{3}, Type::kString);
  const ExprId threshold = query.AddLiteral(std::string{"m"}, Type::kString);
  const ExprId predicate = query.AddBinary(name, threshold, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate = AggregateExpression{.input = name, .operation = AggregatingOperation::kCount, .type = Type::kInt64};
  query.output = Field{.name = "count_string_filter", .type = Type::kInt64};
  return query;
}

int64_t GetSingleInt64Result(const Table &table) {
  EXPECT_EQ(table.size(), 1);
  EXPECT_EQ(table[0].size(), 1);
  return std::get<int64_t>(table[0][0]);
}

TEST(QueryPlanTest, BuildsExpectedExpressionGraph) {
  const QueryPlan plan = MakeSumWherePlan();

  ASSERT_EQ(plan.expressions.size(), 5);
  ASSERT_TRUE(plan.filter.has_value());
  EXPECT_EQ(plan.aggregate.input, 3);
  EXPECT_EQ(plan.aggregate.operation, AggregatingOperation::kSum);
  EXPECT_EQ(plan.aggregate.type, Type::kInt64);
  EXPECT_EQ(plan.output.name, "result");
  EXPECT_EQ(plan.output.type, Type::kInt64);
  EXPECT_EQ(GetExpressionType(plan, *plan.filter), Type::kBool);

  const auto *x = std::get_if<ColumnRefExpression>(&plan.expressions[0]);
  ASSERT_NE(x, nullptr);
  EXPECT_EQ(x->column, 0);
  EXPECT_EQ(x->type, Type::kInt64);
}

TEST(InterpreterTest, ExecutesSumWherePlan) {
  const QueryPlan plan = MakeSumWherePlan();
  const Table input{
      Row{int64_t{1}, int64_t{2}, int64_t{10}, std::string{"keep"}},
      Row{int64_t{5}, int64_t{6}, int64_t{7}, std::string{"skip"}},
      Row{int64_t{3}, int64_t{4}, int64_t{100}, std::string{"keep"}},
  };

  const TreeInterpreter compiler;
  const std::unique_ptr<ICompiledQuery> compiled = compiler.Compile(plan);

  EXPECT_EQ(GetSingleInt64Result(compiled->Execute(input)), 10);
}

TEST(InterpreterTest, ExecutesCountWithFilter) {
  QueryPlan plan;
  const ExprId x = plan.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId limit = plan.AddLiteral(int64_t{10}, Type::kInt64);
  const ExprId predicate = plan.AddBinary(x, limit, BinaryOperation::kLessThan, Type::kBool);
  plan.filter = predicate;
  plan.aggregate = AggregateExpression{.input = x, .operation = AggregatingOperation::kCount, .type = Type::kInt64};
  plan.output = Field{.name = "count", .type = Type::kInt64};

  const Table input{
      Row{int64_t{1}},
      Row{int64_t{10}},
      Row{int64_t{9}},
  };

  const TreeInterpreter compiler;
  const std::unique_ptr<ICompiledQuery> compiled = compiler.Compile(plan);

  EXPECT_EQ(GetSingleInt64Result(compiled->Execute(input)), 2);
}

TEST(InterpreterTest, LambdaInterpreterMatchesReferenceInterpreter) {
  const QueryPlan plan = MakeSumWherePlan();
  const Table input{
      Row{int64_t{1}, int64_t{2}, int64_t{10}, std::string{"keep"}},
      Row{int64_t{5}, int64_t{6}, int64_t{7}, std::string{"skip"}},
      Row{int64_t{3}, int64_t{4}, int64_t{100}, std::string{"keep"}},
  };

  const TreeInterpreter reference_compiler;
  const LambdaInterpreter lambda_compiler;

  const std::unique_ptr<ICompiledQuery> reference = reference_compiler.Compile(plan);
  const std::unique_ptr<ICompiledQuery> lambda = lambda_compiler.Compile(plan);

  EXPECT_EQ(GetSingleInt64Result(lambda->Execute(input)), GetSingleInt64Result(reference->Execute(input)));
}

TEST(InterpreterTest, StringFilterWorksForTreeAndLambdaInterpreters) {
  const QueryPlan plan = MakeStringCountPlan();
  const Table input{
      Row{int64_t{1}, int64_t{2}, int64_t{3}, std::string{"abc"}},
      Row{int64_t{1}, int64_t{2}, int64_t{3}, std::string{"zzz"}},
      Row{int64_t{1}, int64_t{2}, int64_t{3}, std::string{"bbb"}},
  };

  const TreeInterpreter tree_compiler;
  const LambdaInterpreter lambda_compiler;

  const std::unique_ptr<ICompiledQuery> tree = tree_compiler.Compile(plan);
  const std::unique_ptr<ICompiledQuery> lambda = lambda_compiler.Compile(plan);

  EXPECT_EQ(GetSingleInt64Result(tree->Execute(input)), 2);
  EXPECT_EQ(GetSingleInt64Result(lambda->Execute(input)), 2);
}

}  // namespace
}  // namespace chaosdb
