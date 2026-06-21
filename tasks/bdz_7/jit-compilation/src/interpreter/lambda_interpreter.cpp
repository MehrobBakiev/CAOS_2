#include "src/interpreter/lambda_interpreter.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace chaosdb {
namespace {

using RowEvaluator = std::function<Value(const Row &)>;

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

std::vector<RowEvaluator> BuildEvaluators(const QueryPlan &query) {
  std::vector<RowEvaluator> evaluators;
  evaluators.reserve(query.expressions.size());

  for (const Expression &expression : query.expressions) {
    std::visit(
        [&](const auto &node) {
          using Node = std::decay_t<decltype(node)>;
          if constexpr (std::is_same_v<Node, ColumnRefExpression>) {
            evaluators.emplace_back([column = node.column](const Row &row) -> Value { return row[column]; });
          } else if constexpr (std::is_same_v<Node, LiteralExpression>) {
            evaluators.emplace_back([value = node.value](const Row &) -> Value { return value; });
          } else if constexpr (std::is_same_v<Node, BinaryExpression>) {
            if (node.lhs >= evaluators.size() || node.rhs >= evaluators.size()) {
              throw std::out_of_range("binary expression references unknown input");
            }
            const RowEvaluator lhs = evaluators[node.lhs];
            const RowEvaluator rhs = evaluators[node.rhs];
            switch (node.operation) {
              case BinaryOperation::kAdd:
                evaluators.emplace_back([lhs, rhs, type = node.type](const Row &row) -> Value {
                  return EvaluateAdd(lhs(row), rhs(row), type);
                });
                break;
              case BinaryOperation::kLessThan:
                evaluators.emplace_back([lhs, rhs, input_type = GetExpressionType(query, node.lhs)](const Row &row) -> Value {
                  return EvaluateLessThan(lhs(row), rhs(row), input_type);
                });
                break;
            }
          }
        },
        expression);
  }

  return evaluators;
}

std::function<Table(const Table &)> BuildExecuteLambda(const QueryPlan &query) {
  const std::vector<RowEvaluator> evaluators = BuildEvaluators(query);

  std::optional<std::function<bool(const Row &)>> predicate;
  if (query.filter.has_value()) {
    if (*query.filter >= evaluators.size()) {
      throw std::out_of_range("filter expression id is out of range");
    }
    const RowEvaluator predicate_eval = evaluators[*query.filter];
    predicate = [predicate_eval](const Row &row) -> bool { return AsBool(predicate_eval(row)); };
  }

  if (query.aggregate.input >= evaluators.size()) {
    throw std::out_of_range("aggregate expression id is out of range");
  }
  const RowEvaluator aggregate_input = evaluators[query.aggregate.input];
  const AggregatingOperation operation = query.aggregate.operation;
  const bool sum_supported = query.aggregate.type == Type::kInt64;

  if (operation == AggregatingOperation::kSum && !sum_supported) {
    throw std::runtime_error("sum aggregate currently supports only int64");
  }

  return [predicate, aggregate_input, operation](const Table &table) -> Table {
    int64_t result = 0;
    for (const Row &row : table) {
      if (predicate.has_value() && !(*predicate)(row)) {
        continue;
      }

      switch (operation) {
        case AggregatingOperation::kSum:
          result += AsInt64(aggregate_input(row));
          break;
        case AggregatingOperation::kCount:
          ++result;
          break;
      }
    }

    return Table{Row{result}};
  };
}

class LambdaInterpretedQuery final : public ICompiledQuery {
 public:
  explicit LambdaInterpretedQuery(std::function<Table(const Table &)> execute) : execute_(std::move(execute)) {}

  Table Execute(const Table &table) const override { return execute_(table); }

 private:
  std::function<Table(const Table &)> execute_;
};

}  // namespace

std::unique_ptr<ICompiledQuery> LambdaInterpreter::Compile(const QueryPlan &query) const {
  return std::make_unique<LambdaInterpretedQuery>(BuildExecuteLambda(query));
}

}  // namespace chaosdb
