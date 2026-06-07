#include "src/jit/codegen.h"

#include <string>

#include "gtest/gtest.h"
#include "src/query_plan.h"
#include "src/types.h"

namespace chaosdb {
namespace {

TEST(SourceGeneratorTest, Simple) {
  QueryPlan query;
  const ExprId x = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId y = query.AddColumnRef(ColumnId{1}, Type::kInt64);
  const ExprId z = query.AddColumnRef(ColumnId{2}, Type::kInt64);
  const ExprId sum = query.AddBinary(x, y, BinaryOperation::kAdd, Type::kInt64);
  const ExprId predicate = query.AddBinary(sum, z, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate = AggregateExpression{.input = sum, .operation = AggregatingOperation::kSum, .type = Type::kInt64};
  query.output = Field{.name = "result", .type = Type::kInt64};

  const std::string source = SourceGenerator{}.Generate(query);

  // YOUR TEST GOES HERE
}

}  // namespace
}  // namespace chaosdb
