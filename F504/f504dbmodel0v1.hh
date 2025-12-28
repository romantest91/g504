#ifndef F504DBMODEL0V1_HH
#define F504DBMODEL0V1_HH

#include "../F504/f504timescale2v1.hh"

#include <cstdlib>
#include <cstddef>
#include "f504timescale2v1.hh"
#include "f504dbcrud1v1.hh"
#include <vector>
#include <string>

/* --------------------------------------------- */
/* DATABASE MODEL OPERATIONS - 数据库模型操作
/* --------------------------------------------- */

namespace db
{

// 模型操作类
class model_ops_t
{
public:
  explicit model_ops_t(std::shared_ptr<pg_conn_t> _conn);
  explicit model_ops_t(pg_conn_t* _conn);

  // 插入指标数据
  crud_result_t insert_metric_(const metric_t& _metric);

  // 批量插入指标数据
  crud_result_t insert_metrics_(const std::vector<metric_t>& _metrics);

  // 插入采样数据
  crud_result_t insert_sample_(const sample_t& _sample);

  // 批量插入采样数据
  crud_result_t insert_samples_(const std::vector<sample_t>& _samples);

  // 查询时间范围数据
  query_result_t query_range_(const std::string& _table,
                               const time_range_t& _range,
                               const std::string& _device_id = "");

  // 聚合数据查询
  query_result_t aggregate_data_(const std::string& _table,
                                  const time_range_t& _range,
                                  const std::string& _aggregate_func,  // avg, sum, max, min, count
                                  const std::string& _group_by = "");  // time_bucket('1 hour', time)

  // 按设备查询
  query_result_t query_by_device_(const std::string& _table,
                                   const std::string& _device_id,
                                   const time_range_t& _range);

  // 获取最新数据点
  query_result_t get_latest_(const std::string& _table,
                             const std::string& _device_id = "");

private:
  crud_ops_t crud_;

  std::string format_timestamp_(const std::chrono::system_clock::time_point& _tp) const;
};

} // namespace db

/* --------------------------------------------- */



#endif
