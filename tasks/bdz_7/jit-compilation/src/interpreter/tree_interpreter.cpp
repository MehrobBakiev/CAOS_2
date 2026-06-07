#include "src/interpreter/tree_interpreter.h"

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace chaosdb {
namespace {

Value EvaluateAdd(const Value &lhs, const Value &rhs, Type type) {
  switch (type) {
    case Type::kInt64:
      return AsInt64(lhs) + AsInt64(rhs);
    case Type::kString:
      return std::get<std::string>(lhs) + std::get<std::string>(rhs);
    default:
      throw std::runtime_error("add operation supports only int64 and string");
  }
}

Value EvaluateLessThan(const Value &lhs, const Value &rhs, Type type) {
  switch (type) {
    case Type::kInt64:
      return AsInt64(lhs) < AsInt64(rhs);
    case Type::kString:
      return std::get<std::string>(lhs) < std::get<std::string>(rhs);
    default:
      throw std::runtime_error("less-than operation supports only int64 and string");
  }
}

Value EvaluateExpression(const QueryPlan &query, ExprId expr, const Table &table, std::size_t row) {
  return std::visit(
      [&](const auto &node) -> Value {
        using Node = std::decay_t<decltype(node)>;
        if constexpr (std::is_same_v<Node, ColumnRefExpression>) {
          return table[row][node.column];
        } else if constexpr (std::is_same_v<Node, LiteralExpression>) {
          return node.value;
        } else if constexpr (std::is_same_v<Node, BinaryExpression>) {
          const Value lhs = EvaluateExpression(query, node.lhs, table, row);
          const Value rhs = EvaluateExpression(query, node.rhs, table, row);

          switch (node.operation) {
            case BinaryOperation::kAdd:
              return EvaluateAdd(lhs, rhs, node.type);
            case BinaryOperation::kLessThan:
              return EvaluateLessThan(lhs, rhs, GetExpressionType(query, node.lhs));
          }
        }

        throw std::runtime_error("unsupported expression node");
      },
      query.expressions[expr]);
}

class InterpretedQuery final : public ICompiledQuery {
 public:
  explicit InterpretedQuery(QueryPlan query) : query_(std::move(query)) {}

  Table Execute(const Table &table) const override {
    int64_t result = 0;
    for (std::size_t row = 0; row < table.size(); ++row) {
      if (query_.filter.has_value() && !AsBool(EvaluateExpression(query_, *query_.filter, table, row))) {
        continue;
      }

      switch (query_.aggregate.operation) {
        case AggregatingOperation::kSum:
          result += AsInt64(EvaluateExpression(query_, query_.aggregate.input, table, row));
          break;
        case AggregatingOperation::kCount:
          ++result;
          break;
      }
    }

    return Table{Row{result}};
  }

 private:
  QueryPlan query_;
};

}  // namespace

std::unique_ptr<ICompiledQuery> TreeInterpreter::Compile(const QueryPlan &query) const {
  return std::make_unique<InterpretedQuery>(query);
}

}  // namespace chaosdb
