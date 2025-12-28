#include "../F504/f504dbmodel1v1.hh"

#include "f504dbmodel1v1.hh"
#include <iostream>
#include <random>

/* --------------------------------------------- */
/* DATABASE MODEL FOR DEMO IMPLEMENTATION - 数据库模型演示实现
/* --------------------------------------------- */

namespace db
{

demo_model_t::demo_model_t(std::shared_ptr<pg_conn_t> _conn)
  : conn_(_conn)
  , model_ops_(_conn)
  , ts_advanced_(_conn)
  , crud_(_conn)
{
}

bool demo_model_t::init_schema_()
{
  // 创建 metrics 表
  crud_.execute_("DROP TABLE IF EXISTS metrics CASCADE");
  crud_.execute_("CREATE TABLE metrics ("
                 "id BIGSERIAL PRIMARY KEY, "
                 "time TIMESTAMP NOT NULL, "
                 "metric_name VARCHAR(100) NOT NULL, "
                 "device_id VARCHAR(100) NOT NULL, "
                 "value DOUBLE PRECISION NOT NULL)");

  // 创建 samples 表
  crud_.execute_("DROP TABLE IF EXISTS samples CASCADE");
  crud_.execute_("CREATE TABLE samples ("
                 "id BIGSERIAL PRIMARY KEY, "
                 "time TIMESTAMP NOT NULL, "
                 "sensor_id VARCHAR(100) NOT NULL, "
                 "temperature DOUBLE PRECISION, "
                 "humidity DOUBLE PRECISION, "
                 "pressure DOUBLE PRECISION, "
                 "location VARCHAR(200))");

  // 确保 TimescaleDB 扩展已启用
  crud_.execute_("CREATE EXTENSION IF NOT EXISTS timescaledb CASCADE");

  // 创建 TimescaleDB 超表
  hypertable_config_t ht_config;
  ht_config.time_column = "time";
  ht_config.chunk_time_interval = 86400;  // 1 day

  timescale_ops_t ts_ops(conn_);
  ts_ops.create_hypertable_("metrics", ht_config);
  ts_ops.create_hypertable_("samples", ht_config);

  return true;
}

bool demo_model_t::create_sample_data_()
{
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_real_distribution<double> temp_dist(15.0, 35.0);
  std::uniform_real_distribution<double> humidity_dist(30.0, 90.0);
  std::uniform_real_distribution<double> pressure_dist(980.0, 1020.0);
  std::uniform_real_distribution<double> value_dist(0.0, 100.0);

  // 生成指标数据
  std::vector<metric_t> metrics;
  auto now = std::chrono::system_clock::now();

  for (int i = 0; i < 100; ++i)
  {
    metric_t metric;
    metric.time = now - std::chrono::hours(i);
    metric.metric_name = "temperature";
    metric.device_id = "device_" + std::to_string(i % 5);
    metric.value = value_dist(gen);
    metrics.push_back(metric);
  }

  model_ops_.insert_metrics_(metrics);

  // 生成采样数据
  std::vector<sample_t> samples;
  for (int i = 0; i < 50; ++i)
  {
    sample_t sample;
    sample.time = now - std::chrono::hours(i);
    sample.sensor_id = "sensor_" + std::to_string(i % 3);
    sample.temperature = temp_dist(gen);
    sample.humidity = humidity_dist(gen);
    sample.pressure = pressure_dist(gen);
    sample.location = "location_" + std::to_string(i % 2);
    samples.push_back(sample);
  }

  model_ops_.insert_samples_(samples);

  return true;
}

void demo_model_t::demo_queries_()
{
  std::cout << "--- Query Demo ---" << std::endl;

  time_range_t range;
  range.start = std::chrono::system_clock::now() - std::chrono::hours(24);
  range.end = std::chrono::system_clock::now();

  query_result_t result = model_ops_.query_range_("metrics", range);
  std::cout << "Found " << result.row_count_() << " metrics in last 24 hours" << std::endl;

  query_result_t latest = model_ops_.get_latest_("metrics");
  if (latest.is_valid_() && latest.row_count_() > 0)
  {
    auto row = latest.row_(0);
    std::cout << "Latest metric: device=" << row.get_string_("device_id").value_or("N/A")
              << ", value=" << row.get_double_("value").value_or(0.0) << std::endl;
  }

  std::cout << std::endl;
}

void demo_model_t::demo_aggregations_()
{
  std::cout << "--- Aggregation Demo ---" << std::endl;

  time_range_t range;
  range.start = std::chrono::system_clock::now() - std::chrono::hours(24);
  range.end = std::chrono::system_clock::now();

  query_result_t result = model_ops_.aggregate_data_("metrics", range,
                                                      "AVG(value)",
                                                      "time_bucket('1 hour', time)");

  std::cout << "Hourly averages:" << std::endl;
  for (const auto& row : result)
  {
    auto time_bucket = row.get_string_("time_bucket");
    auto avg_value = row.get_double_("aggregated_value");
    std::cout << "  " << time_bucket.value_or("N/A")
              << ": " << avg_value.value_or(0.0) << std::endl;
  }

  std::cout << std::endl;
}

void demo_model_t::demo_timescale_features_()
{
  std::cout << "--- TimescaleDB Features Demo ---" << std::endl;

  // 列出块
  timescale_ops_t ts_ops(conn_);
  query_result_t chunks = ts_ops.list_chunks_("metrics");
  std::cout << "Chunks in metrics table: " << chunks.row_count_() << std::endl;

  // 创建连续聚合
  continuous_agg_config_t agg_config;
  agg_config.view_name = "metrics_hourly";
  agg_config.source_table = "metrics";
  agg_config.time_column = "time";
  agg_config.aggregate_expr = "AVG(value) AS avg_value, MAX(value) AS max_value";
  agg_config.group_by_expr = "time_bucket('1 hour', time), device_id";

  crud_result_t result = ts_advanced_.create_continuous_aggregate_(agg_config);
  if (result.success)
  {
    std::cout << "Continuous aggregate created successfully" << std::endl;
  }

  std::cout << std::endl;
}

} // namespace db

/* --------------------------------------------- */


