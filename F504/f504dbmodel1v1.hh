#ifndef F504DBMODEL1V1_HH
#define F504DBMODEL1V1_HH

#include "../F504/f504dbmodel0v1.hh"
#include "../F504/f504dbcrud1v1.hh"

#include <cstdlib>
#include <cstddef>
#include "f504dbmodel0v1.hh"
#include "f504timescale1v1.hh"

/* --------------------------------------------- */
/* DATABASE MODEL FOR DEMO - 数据库模型（演示用）
/* --------------------------------------------- */

namespace db
{

// 演示用的模型操作扩展
class demo_model_t
{
public:
  explicit demo_model_t(std::shared_ptr<pg_conn_t> _conn);

  // 初始化数据库表结构
  bool init_schema_();

  // 创建示例数据
  bool create_sample_data_();

  // 演示查询
  void demo_queries_();

  // 演示聚合
  void demo_aggregations_();

  // 演示 TimescaleDB 功能
  void demo_timescale_features_();

private:
  std::shared_ptr<pg_conn_t> conn_;
  model_ops_t model_ops_;
  timescale_advanced_t ts_advanced_;
  crud_ops_t crud_;
};

} // namespace db

/* --------------------------------------------- */



#endif
