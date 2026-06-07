#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

#include "src/table.h"
#include "src/types.h"

namespace chaosdb {

enum class BinaryOperation {
  kAdd,
  kLessThan,
};

using ExprId = std::size_t;

struct ColumnRefExpression {
  ColumnId column;
  Type type;
};

struct LiteralExpression {
  Value value;
  Type type;
};

struct BinaryExpression {
  ExprId lhs;
  ExprId rhs;
  BinaryOperation operation;
  Type type;
};

using Expression = std::variant<ColumnRefExpression, LiteralExpression, BinaryExpression>;

enum class AggregatingOperation { kSum, kCount };

struct AggregateExpression {
  ExprId input;
  AggregatingOperation operation;
  Type type;
};

struct QueryPlan {
  std::vector<Expression> expressions;
  std::optional<ExprId> filter;
  AggregateExpression aggregate;
  Field output;

  ExprId AddColumnRef(ColumnId column, Type type) {
    expressions.emplace_back(ColumnRefExpression{.column = column, .type = type});
    return expressions.size() - 1;
  }

  ExprId AddLiteral(Value value, Type type) {
    expressions.emplace_back(LiteralExpression{.value = std::move(value), .type = type});
    return expressions.size() - 1;
  }

  ExprId AddBinary(ExprId lhs, ExprId rhs, BinaryOperation operation, Type type) {
    expressions.emplace_back(BinaryExpression{.lhs = lhs, .rhs = rhs, .operation = operation, .type = type});
    return expressions.size() - 1;
  }
};

inline Type GetExpressionType(const Expression &expr) {
  return std::visit([](const auto &node) { return node.type; }, expr);
}

inline Type GetExpressionType(const QueryPlan &plan, ExprId expr) {
  if (expr >= plan.expressions.size()) {
    throw std::out_of_range("expression id is out of range");
  }
  return GetExpressionType(plan.expressions[expr]);
}

}  // namespace chaosdb
