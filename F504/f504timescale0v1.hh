#ifndef F504TIMESCALE0V1_HH
#define F504TIMESCALE0V1_HH

#include "../F504/f504dbcrud2v1.hh"

struct hypertable_config_t;
struct compression_config_t;

#include <cstdlib>
#include <cstddef>
#include "f504dbcrud1v1.hh"
#include <string>
#include <vector>

/* --------------------------------------------- */
/* TIMESCALEDB OPERATIONS - TimescaleDB操作
/* --------------------------------------------- */

namespace db
{

// TimescaleDB 超表配置
struct hypertable_config_t
{
  std::string time_column;           // 时间列名
  std::string partitioning_column;    // 分区列名（可选）
  int chunk_time_interval;            // 块时间间隔（秒）
  std::string partitioning_func;     // 分区函数（可选）

  hypertable_config_t()
    : time_column("time")
    , chunk_time_interval(86400)  // 默认1天
  {}
};

// TimescaleDB 压缩配置
struct compression_config_t
{
  std::vector<std::string> compress_columns;  // 要压缩的列
  int segment_by_columns;                     // 分段列数
  int order_by_columns;                       // 排序列数

  compression_config_t()
    : segment_by_columns(1)
    , order_by_columns(1)
  {}
};

// TimescaleDB 操作类
class timescale_ops_t
{
public:
  explicit timescale_ops_t(std::shared_ptr<pg_conn_t> _conn);
  explicit timescale_ops_t(pg_conn_t* _conn);

  // 创建超表
  crud_result_t create_hypertable_(const std::string& _table,
                                    const hypertable_config_t& _config);

  // 检查是否为超表
  bool is_hypertable_(const std::string& _table);

  // 添加块
  crud_result_t add_chunk_(const std::string& _table,
                           const std::string& _chunk_name);

  // 压缩块
  crud_result_t compress_chunk_(const std::string& _chunk_name);

  // 启用压缩
  crud_result_t enable_compression_(const std::string& _table,
                                     const compression_config_t& _config);

  // 禁用压缩
  crud_result_t disable_compression_(const std::string& _table);

  // 查询块信息
  query_result_t list_chunks_(const std::string& _table);

  // 删除旧数据（基于时间）
  crud_result_t drop_chunks_(const std::string& _table,
                              const std::string& _older_than);

private:
  crud_ops_t crud_;
};

} // namespace db

/* --------------------------------------------- */



#endif
