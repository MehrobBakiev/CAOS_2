#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "src/compiler.h"
#include "src/interpreter/lambda_interpreter.h"
#include "src/interpreter/tree_interpreter.h"
#include "src/jit/jit.h"
#include "src/query_plan.h"
#include "src/table.h"
#include "tests/gen.h"

namespace chaosdb {
namespace {

using Clock = std::chrono::steady_clock;
using Milliseconds = std::chrono::duration<double, std::milli>;

struct DatasetSpec {
  std::string name;
  Table table;
};

struct QuerySpec {
  std::string name;
  QueryPlan plan;
  std::size_t dataset_idx;
  double expected_speedup;
};

struct BenchmarkMetrics {
  double compile_ms;
  std::vector<double> execute_runs_ms;
  double execute_ms;
  int64_t output;
};

Table GenerateTable(const Schema &schema, uint32_t rows) {
  Generator generator(2101, schema);

  Table table;
  table.reserve(rows);
  for (uint32_t i = 0; i < rows; ++i) {
    table.emplace_back(generator.GenerateRow());
  }

  return table;
}

Schema MakeIntSchema() {
  return Schema{
      Field{.name = "intA", .type = Type::kInt64},
      Field{.name = "intB", .type = Type::kInt64},
      Field{.name = "intC", .type = Type::kInt64},
  };
}

Schema MakeStringSchema() {
  return Schema{
      Field{.name = "intA", .type = Type::kInt64},
      Field{.name = "strX", .type = Type::kString},
      Field{.name = "strY", .type = Type::kString},
      Field{.name = "strZ", .type = Type::kString},
  };
}

QueryPlan MakeSimpleIntQuery() {
  // SELECT sum(intA + intB) WHERE intA + intB < intC
  QueryPlan query;
  const ExprId a = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId b = query.AddColumnRef(ColumnId{1}, Type::kInt64);
  const ExprId c = query.AddColumnRef(ColumnId{2}, Type::kInt64);
  const ExprId sum = query.AddBinary(a, b, BinaryOperation::kAdd, Type::kInt64);
  const ExprId predicate = query.AddBinary(sum, c, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate = AggregateExpression{.input = sum, .operation = AggregatingOperation::kSum, .type = Type::kInt64};
  query.output = Field{.name = "sum_ab", .type = Type::kInt64};
  return query;
}

QueryPlan MakeComplexIntQuery() {
  // SELECT sum(complex_expr) WHERE left_complex < right_complex
  QueryPlan query;
  const ExprId a = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId b = query.AddColumnRef(ColumnId{1}, Type::kInt64);
  const ExprId c = query.AddColumnRef(ColumnId{2}, Type::kInt64);

  const ExprId k7 = query.AddLiteral(int64_t{7}, Type::kInt64);
  const ExprId k11 = query.AddLiteral(int64_t{11}, Type::kInt64);
  const ExprId k13 = query.AddLiteral(int64_t{13}, Type::kInt64);
  const ExprId k17 = query.AddLiteral(int64_t{17}, Type::kInt64);
  const ExprId k19 = query.AddLiteral(int64_t{19}, Type::kInt64);
  const ExprId k23 = query.AddLiteral(int64_t{23}, Type::kInt64);
  const ExprId k29 = query.AddLiteral(int64_t{29}, Type::kInt64);
  const ExprId k31 = query.AddLiteral(int64_t{31}, Type::kInt64);
  const ExprId k37 = query.AddLiteral(int64_t{37}, Type::kInt64);
  const ExprId k41 = query.AddLiteral(int64_t{41}, Type::kInt64);

  ExprId left = query.AddBinary(a, b, BinaryOperation::kAdd, Type::kInt64);
  left = query.AddBinary(left, c, BinaryOperation::kAdd, Type::kInt64);
  left = query.AddBinary(left, k7, BinaryOperation::kAdd, Type::kInt64);
  left = query.AddBinary(left, a, BinaryOperation::kAdd, Type::kInt64);
  left = query.AddBinary(left, k13, BinaryOperation::kAdd, Type::kInt64);
  left = query.AddBinary(left, b, BinaryOperation::kAdd, Type::kInt64);
  left = query.AddBinary(left, k19, BinaryOperation::kAdd, Type::kInt64);
  left = query.AddBinary(left, c, BinaryOperation::kAdd, Type::kInt64);
  left = query.AddBinary(left, k29, BinaryOperation::kAdd, Type::kInt64);

  ExprId right = query.AddBinary(b, c, BinaryOperation::kAdd, Type::kInt64);
  right = query.AddBinary(right, a, BinaryOperation::kAdd, Type::kInt64);
  right = query.AddBinary(right, k11, BinaryOperation::kAdd, Type::kInt64);
  right = query.AddBinary(right, c, BinaryOperation::kAdd, Type::kInt64);
  right = query.AddBinary(right, k17, BinaryOperation::kAdd, Type::kInt64);
  right = query.AddBinary(right, b, BinaryOperation::kAdd, Type::kInt64);
  right = query.AddBinary(right, k23, BinaryOperation::kAdd, Type::kInt64);
  right = query.AddBinary(right, a, BinaryOperation::kAdd, Type::kInt64);
  right = query.AddBinary(right, k31, BinaryOperation::kAdd, Type::kInt64);

  const ExprId complex_expr = query.AddBinary(left, k37, BinaryOperation::kAdd, Type::kInt64);
  const ExprId right_shifted = query.AddBinary(right, k41, BinaryOperation::kAdd, Type::kInt64);
  const ExprId predicate = query.AddBinary(complex_expr, right_shifted, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate =
      AggregateExpression{.input = complex_expr, .operation = AggregatingOperation::kSum, .type = Type::kInt64};
  query.output = Field{.name = "sum_complex", .type = Type::kInt64};
  return query;
}

QueryPlan MakeCountIntQuery() {
  // SELECT count(intA) WHERE intA < intB
  QueryPlan query;
  const ExprId a = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId b = query.AddColumnRef(ColumnId{1}, Type::kInt64);
  const ExprId predicate = query.AddBinary(a, b, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate = AggregateExpression{.input = a, .operation = AggregatingOperation::kCount, .type = Type::kInt64};
  query.output = Field{.name = "count_a", .type = Type::kInt64};
  return query;
}

QueryPlan MakeShiftedSumIntQuery() {
  // SELECT sum(intB) WHERE intA + 100 < intC
  QueryPlan query;
  const ExprId a = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId b = query.AddColumnRef(ColumnId{1}, Type::kInt64);
  const ExprId c = query.AddColumnRef(ColumnId{2}, Type::kInt64);
  const ExprId hundred = query.AddLiteral(int64_t{100}, Type::kInt64);
  const ExprId shifted_a = query.AddBinary(a, hundred, BinaryOperation::kAdd, Type::kInt64);
  const ExprId predicate = query.AddBinary(shifted_a, c, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate = AggregateExpression{.input = b, .operation = AggregatingOperation::kSum, .type = Type::kInt64};
  query.output = Field{.name = "sum_b", .type = Type::kInt64};
  return query;
}

QueryPlan MakeStringCountQuery() {
  // SELECT count(intA) WHERE strX + strY < strZ
  QueryPlan query;
  const ExprId a = query.AddColumnRef(ColumnId{0}, Type::kInt64);
  const ExprId str_x = query.AddColumnRef(ColumnId{1}, Type::kString);
  const ExprId str_y = query.AddColumnRef(ColumnId{2}, Type::kString);
  const ExprId str_z = query.AddColumnRef(ColumnId{3}, Type::kString);
  const ExprId lhs = query.AddBinary(str_x, str_y, BinaryOperation::kAdd, Type::kString);
  const ExprId predicate = query.AddBinary(lhs, str_z, BinaryOperation::kLessThan, Type::kBool);

  query.filter = predicate;
  query.aggregate = AggregateExpression{.input = a, .operation = AggregatingOperation::kCount, .type = Type::kInt64};
  query.output = Field{.name = "count_string_predicate", .type = Type::kInt64};
  return query;
}

int64_t ExtractSingleInt64(const Table &table) { return std::get<int64_t>(table.at(0).at(0)); }

template <class Compiler>
BenchmarkMetrics RunBenchmark(const Compiler &compiler, const QueryPlan &query, const Table &table,
                              std::size_t execute_iterations) {
  const auto compile_start = Clock::now();
  std::unique_ptr<ICompiledQuery> compiled = compiler.Compile(query);
  const double compile_ms = std::chrono::duration_cast<Milliseconds>(Clock::now() - compile_start).count();

  double best_execute_ms = std::numeric_limits<double>::max();
  int64_t output = 0;
  std::vector<double> execute_runs_ms;
  execute_runs_ms.reserve(execute_iterations);
  for (std::size_t iteration = 0; iteration < execute_iterations; ++iteration) {
    const auto execute_start = Clock::now();
    const Table result = compiled->Execute(table);
    const double execute_ms = std::chrono::duration_cast<Milliseconds>(Clock::now() - execute_start).count();
    execute_runs_ms.push_back(execute_ms);
    best_execute_ms = std::min(best_execute_ms, execute_ms);
    output = ExtractSingleInt64(result);
  }

  return BenchmarkMetrics{
      .compile_ms = compile_ms,
      .execute_runs_ms = std::move(execute_runs_ms),
      .execute_ms = best_execute_ms,
      .output = output,
  };
}

void PrintMetrics(const std::string &query_name, const std::string &dataset_name, const std::string &backend,
                  const BenchmarkMetrics &metrics) {
  std::cout << std::fixed << std::setprecision(3);
  std::cout << "[benchmark] query=" << query_name << " dataset=" << dataset_name << " backend=" << backend
            << " compile_ms=" << metrics.compile_ms << " execute_runs_ms=[";
  for (std::size_t i = 0; i < metrics.execute_runs_ms.size(); ++i) {
    if (i != 0) {
      std::cout << ", ";
    }
    std::cout << metrics.execute_runs_ms[i];
  }
  std::cout << "] best_execute_ms=" << metrics.execute_ms << " output=" << metrics.output << '\n';
}

std::vector<DatasetSpec> BuildDatasets() {
  const Schema int_schema = MakeIntSchema();
  const Schema string_schema = MakeStringSchema();
  return {
      DatasetSpec{
          .name = "int_1m",
          .table = GenerateTable(int_schema, 1'000'000),
      },
      DatasetSpec{
          .name = "string_1m",
          .table = GenerateTable(string_schema, 1'000'000),
      },
  };
}

TEST(BenchmarkTest, CompilationBeatsInterpretation) {
  const std::vector<DatasetSpec> datasets = BuildDatasets();
  const std::vector<QuerySpec> queries = {
      QuerySpec{
          .name = "simple_int",
          .plan = MakeSimpleIntQuery(),
          .dataset_idx = 0,
          .expected_speedup = 1.8,
      },
      QuerySpec{
          .name = "complex_int",
          .plan = MakeComplexIntQuery(),
          .dataset_idx = 0,
          .expected_speedup = 10.0,
      },
      QuerySpec{
          .name = "count_int",
          .plan = MakeCountIntQuery(),
          .dataset_idx = 0,
          .expected_speedup = 1.8,
      },
      QuerySpec{
          .name = "shifted_sum_int",
          .plan = MakeShiftedSumIntQuery(),
          .dataset_idx = 0,
          .expected_speedup = 1.8,
      },
      QuerySpec{
          .name = "string_count",
          .plan = MakeStringCountQuery(),
          .dataset_idx = 1,
          .expected_speedup = 1.8,
      },
  };

  const TreeInterpreter tree_interpreter;
  const LambdaInterpreter lambda_interpreter;
  const JitCompiler jit_o3("-O3", "clang++", "c++23");

  for (const QuerySpec &query : queries) {
    const DatasetSpec &dataset = datasets.at(query.dataset_idx);
    const Table &table = dataset.table;
    const BenchmarkMetrics tree = RunBenchmark(tree_interpreter, query.plan, table, 3);
    const BenchmarkMetrics lambda = RunBenchmark(lambda_interpreter, query.plan, table, 3);
    const BenchmarkMetrics jit = RunBenchmark(jit_o3, query.plan, table, 3);

    PrintMetrics(query.name, dataset.name, "tree", tree);
    PrintMetrics(query.name, dataset.name, "lambda", lambda);
    PrintMetrics(query.name, dataset.name, "jit", jit);

    EXPECT_EQ(lambda.output, tree.output) << "Query: " << query.name;
    EXPECT_EQ(jit.output, tree.output) << "Query: " << query.name;
    ASSERT_GT(jit.execute_ms, 0.0) << "Query: " << query.name;

    const double tree_speedup = tree.execute_ms / jit.execute_ms;
    const double lambda_speedup = lambda.execute_ms / jit.execute_ms;

    EXPECT_GE(tree_speedup, query.expected_speedup)
        << "Query: " << query.name << ", tree execute_ms=" << tree.execute_ms << ", jit execute_ms=" << jit.execute_ms;
    EXPECT_GE(lambda_speedup, query.expected_speedup)
        << "Query: " << query.name << ", lambda execute_ms=" << lambda.execute_ms
        << ", jit execute_ms=" << jit.execute_ms;
  }
}

}  // namespace
}  // namespace chaosdb
