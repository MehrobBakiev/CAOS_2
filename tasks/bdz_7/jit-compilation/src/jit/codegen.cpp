#include "src/jit/codegen.h"

#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>

namespace chaosdb {
namespace {

std::string C(Type t) {
  switch (t) {
    case Type::kInt64:
      return "int64_t";
    case Type::kString:
      return "std::string";
    case Type::kBool:
      return "bool";
  }

  throw std::runtime_error("unknown type");
}

std::string Q(const std::string &s) {
  std::string r;
  for (char c : s) {
    switch (c) {
      case '\\':
        r += "\\\\";
        break;
      case '"':
        r += "\\\"";
        break;
      case '\n':
        r += "\\n";
        break;
      case '\r':
        r += "\\r";
        break;
      case '\t':
        r += "\\t";
        break;
      default:
        r += c;
        break;
    }
  }
  return r;
}

std::string L(const Value &v, Type t) {
  switch (t) {
    case Type::kInt64:
      return std::to_string(std::get<int64_t>(v));
    case Type::kString:
      return "std::string(\"" + Q(std::get<std::string>(v)) + "\")";
    case Type::kBool:
      return std::get<bool>(v) ? "true" : "false";
  }

  throw std::runtime_error("unknown literal type");
}

std::string V(ExprId id) {
  return "v" + std::to_string(id);
}

void R(ExprId id, std::size_t n) {
  if (id >= n) {
    throw std::out_of_range("expression id is out of range");
  }
}

}  // namespace

std::string SourceGenerator::Generate(const QueryPlan &query) const {
  if (query.aggregate.input >= query.expressions.size()) {
    throw std::out_of_range("aggregate expression id is out of range");
  }

  if (query.filter.has_value()) {
    R(*query.filter, query.expressions.size());
    if (GetExpressionType(query, *query.filter) != Type::kBool) {
      throw std::runtime_error("filter expression must be bool");
    }
  }

  if (query.aggregate.operation == AggregatingOperation::kSum &&
      GetExpressionType(query, query.aggregate.input) != Type::kInt64) {
    throw std::runtime_error("sum aggregate currently supports only int64");
  }

  std::ostringstream s;

  s << "#include <cstdint>\n";
  s << "#include <string>\n";
  s << "#include <variant>\n";
  s << "#include <vector>\n\n";

  s << "namespace chaosdb {\n";
  s << "using Value = std::variant<int64_t, std::string, bool>;\n";
  s << "using Row = std::vector<Value>;\n";
  s << "using Table = std::vector<Row>;\n";
  s << "}\n\n";

  s << "extern \"C\" int64_t chaosdb_execute_query(const chaosdb::Table *t) {\n";
  s << "  int64_t a = 0;\n";
  s << "  for (const auto &r : *t) {\n";

  for (std::size_t i = 0; i < query.expressions.size(); ++i) {
    std::visit(
        [&](const auto &n) {
          using N = std::decay_t<decltype(n)>;
          const std::string v = V(i);

          if constexpr (std::is_same_v<N, ColumnRefExpression>) {
            if (n.type == Type::kString) {
              s << "    const " << C(n.type) << " &" << v << " = std::get<" << C(n.type) << ">(r[" << n.column
                << "]);\n";
            } else {
              s << "    const " << C(n.type) << " " << v << " = std::get<" << C(n.type) << ">(r[" << n.column
                << "]);\n";
            }
          } else if constexpr (std::is_same_v<N, LiteralExpression>) {
            s << "    const " << C(n.type) << " " << v << " = " << L(n.value, n.type) << ";\n";
          } else if constexpr (std::is_same_v<N, BinaryExpression>) {
            R(n.lhs, i);
            R(n.rhs, i);

            switch (n.operation) {
              case BinaryOperation::kAdd:
                if (n.type != Type::kInt64 && n.type != Type::kString) {
                  throw std::runtime_error("add operation supports only int64 and string");
                }
                s << "    const " << C(n.type) << " " << v << " = " << V(n.lhs) << " + " << V(n.rhs) << ";\n";
                break;

              case BinaryOperation::kLessThan: {
                const Type t = GetExpressionType(query, n.lhs);
                if (n.type != Type::kBool || GetExpressionType(query, n.rhs) != t) {
                  throw std::runtime_error("invalid less-than expression");
                }
                if (t != Type::kInt64 && t != Type::kString) {
                  throw std::runtime_error("less-than operation supports only int64 and string");
                }
                s << "    const bool " << v << " = " << V(n.lhs) << " < " << V(n.rhs) << ";\n";
                break;
              }
            }
          }
        },
        query.expressions[i]);
  }

  if (query.filter.has_value()) {
    s << "    if (!" << V(*query.filter) << ") {\n";
    s << "      continue;\n";
    s << "    }\n";
  }

  switch (query.aggregate.operation) {
    case AggregatingOperation::kSum:
      s << "    a += " << V(query.aggregate.input) << ";\n";
      break;
    case AggregatingOperation::kCount:
      s << "    ++a;\n";
      break;
  }

  s << "  }\n";
  s << "  return a;\n";
  s << "}\n";

  return s.str();
}

}  // namespace chaosdb