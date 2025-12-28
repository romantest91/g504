#include "../F504/f504dbmodel0v1.hh"

#include "f504dbmodel0v1.hh"
#include <sstream>
#include <iomanip>
#include <ctime>

/* --------------------------------------------- */
/* DATABASE MODEL OPERATIONS IMPLEMENTATION - 数据库模型操作实现
/* --------------------------------------------- */

namespace db
{

model_ops_t::model_ops_t(std::shared_ptr<pg_conn_t> _conn)
  : crud_(_conn)
{
}

model_ops_t::model_ops_t(pg_conn_t* _conn)
  : crud_(_conn)
{
}

std::string model_ops_t::format_timestamp_(const std::chrono::system_clock::time_point& _tp) const
{
  auto time_t = std::chrono::system_clock::to_time_t(_tp);
  std::tm* tm = std::gmtime(&time_t);

  std::ostringstream oss;
  oss << std::put_time(tm, "%Y-%m-%d %H:%M:%S");
  return oss.str();
}

crud_result_t model_ops_t::insert_metric_(const metric_t& _metric)
{
  param_binder_t params;
  params.add_timestamp_(_metric.time);
  params.add_string_(_metric.metric_name);
  params.add_string_(_metric.device_id);
  params.add_double_(_metric.value);

  return crud_.insert_("metrics", {"time", "metric_name", "device_id", "value"}, params);
}

crud_result_t model_ops_t::insert_metrics_(const std::vector<metric_t>& _metrics)
{
  if (_metrics.empty())
  {
    crud_result_t result;
    result.error_message = "No metrics to insert";
    return result;
  }

  batch_ops_t batch(crud_);

  std::vector<std::string> columns = {"time", "metric_name", "device_id", "value"};
  std::vector<std::vector<param_value_t>> rows;

  for (const auto& metric : _metrics)
  {
    std::vector<param_value_t> row;
    row.push_back(metric.time);
    row.push_back(metric.metric_name);
    row.push_back(metric.device_id);
    row.push_back(metric.value);
    rows.push_back(row);
  }

  return batch.batch_insert_("metrics", columns, rows);
}

crud_result_t model_ops_t::insert_sample_(const sample_t& _sample)
{
  param_binder_t params;
  params.add_timestamp_(_sample.time);
  params.add_string_(_sample.sensor_id);
  params.add_double_(_sample.temperature);
  params.add_double_(_sample.humidity);
  params.add_double_(_sample.pressure);
  params.add_string_(_sample.location);

  return crud_.insert_("samples",
                       {"time", "sensor_id", "temperature", "humidity", "pressure", "location"},
                       params);
}

crud_result_t model_ops_t::insert_samples_(const std::vector<sample_t>& _samples)
{
  if (_samples.empty())
  {
    crud_result_t result;
    result.error_message = "No samples to insert";
    return result;
  }

  batch_ops_t batch(crud_);

  std::vector<std::string> columns = {"time", "sensor_id", "temperature", "humidity", "pressure", "location"};
  std::vector<std::vector<param_value_t>> rows;

  for (const auto& sample : _samples)
  {
    std::vector<param_value_t> row;
    row.push_back(sample.time);
    row.push_back(sample.sensor_id);
    row.push_back(sample.temperature);
    row.push_back(sample.humidity);
    row.push_back(sample.pressure);
    row.push_back(sample.location);
    rows.push_back(row);
  }

  return batch.batch_insert_("samples", columns, rows);
}

query_result_t model_ops_t::query_range_(const std::string& _table,
                                          const time_range_t& _range,
                                          const std::string& _device_id)
{
  std::ostringstream oss;
  oss << "SELECT * FROM " << _table
      << " WHERE time >= $1 AND time <= $2";

  param_binder_t params;
  params.add_timestamp_(_range.start);
  params.add_timestamp_(_range.end);

  if (!_device_id.empty())
  {
    oss << " AND device_id = $3";
    params.add_string_(_device_id);
  }

  oss << " ORDER BY time";

  return crud_.query_(oss.str(), params);
}

query_result_t model_ops_t::aggregate_data_(const std::string& _table,
                                             const time_range_t& _range,
                                             const std::string& _aggregate_func,
                                             const std::string& _group_by)
{
  std::ostringstream oss;

  if (!_group_by.empty())
  {
    oss << "SELECT " << _group_by << " AS time_bucket";
  }
  else
  {
    oss << "SELECT time";
  }

  oss << ", " << _aggregate_func << "(value) AS aggregated_value"
      << " FROM " << _table
      << " WHERE time >= $1 AND time <= $2";

  param_binder_t params;
  params.add_timestamp_(_range.start);
  params.add_timestamp_(_range.end);

  if (!_group_by.empty())
  {
    oss << " GROUP BY time_bucket ORDER BY time_bucket";
  }
  else
  {
    oss << " ORDER BY time";
  }

  return crud_.query_(oss.str(), params);
}

query_result_t model_ops_t::query_by_device_(const std::string& _table,
                                              const std::string& _device_id,
                                              const time_range_t& _range)
{
  return query_range_(_table, _range, _device_id);
}

query_result_t model_ops_t::get_latest_(const std::string& _table,
                                         const std::string& _device_id)
{
  std::ostringstream oss;
  oss << "SELECT * FROM " << _table;

  param_binder_t params;

  if (!_device_id.empty())
  {
    oss << " WHERE device_id = $1";
    params.add_string_(_device_id);
  }

  oss << " ORDER BY time DESC LIMIT 1";

  if (params.count_() > 0)
  {
    return crud_.query_(oss.str(), params);
  }
  else
  {
    return crud_.query_(oss.str());
  }
}

} // namespace db

/* --------------------------------------------- */


