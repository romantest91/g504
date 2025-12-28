#ifndef F504TIMESCALE1V1_HH
#define F504TIMESCALE1V1_HH

#include "../F504/f504timescale0v1.hh"

struct continuous_agg_config_t;
struct retention_policy_config_t;

#include <cstdlib>
#include <cstddef>
#include "f504timescale0v1.hh"
#include <string>
#include <chrono>

/* --------------------------------------------- */
/* TIMESCALEDB ADVANCED OPERATIONS - TimescaleDB高级操作
/* --------------------------------------------- */

namespace db
{

// 连续聚合配置
struct continuous_agg_config_t
{
  std::string view_name;
  std::string source_table;
  std::string time_column;
  std::string aggregate_expr;      // 聚合表达式，如 "avg(temperature), max(humidity)"
  std::string group_by_expr;       // 分组表达式，如 "device_id, time_bucket('1 hour', time)"
  std::string where_clause;        // 可选的 WHERE 条件

  continuous_agg_config_t()
  {
  }
};

// 保留策略配置
struct retention_policy_config_t
{
  std::string table_name;
  std::string drop_after;           // 如 "30 days", "1 year"
  bool if_not_exists;

  retention_policy_config_t()
    : drop_after("30 days")
    , if_not_exists(true)
  {}
};

// TimescaleDB 高级操作类
class timescale_advanced_t
{
public:
  explicit timescale_advanced_t(std::shared_ptr<pg_conn_t> _conn);
  explicit timescale_advanced_t(pg_conn_t* _conn);

  // 创建连续聚合
  crud_result_t create_continuous_aggregate_(const continuous_agg_config_t& _config);

  // 删除连续聚合
  crud_result_t drop_continuous_aggregate_(const std::string& _view_name);

  // 刷新连续聚合
  crud_result_t refresh_continuous_aggregate_(const std::string& _view_name,
                                               const std::string& _start_time,
                                               const std::string& _end_time);

  // 添加保留策略
  crud_result_t add_retention_policy_(const retention_policy_config_t& _config);

  // 删除保留策略
  crud_result_t remove_retention_policy_(const std::string& _table_name);

  // 数据分层（Tiering）
  crud_result_t attach_tier_(const std::string& _table_name,
                              const std::string& _tier_name);

  crud_result_t detach_tier_(const std::string& _table_name,
                              const std::string& _tier_name);

  // 查询连续聚合列表
  query_result_t list_continuous_aggregates_();

  // 查询保留策略列表
  query_result_t list_retention_policies_();

private:
  timescale_ops_t ts_ops_;
  crud_ops_t crud_;
};

} // namespace db

/* --------------------------------------------- */



#endif
