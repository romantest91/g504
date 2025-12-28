#ifndef A504DBDEMO0V1_HH
#define A504DBDEMO0V1_HH

#include "../F504/f504dbmodel1v1.hh"

#include <iostream>
#include <string>
#include <memory>
#include <iomanip>
#include <vector>

// 前向声明（构建系统会自动包含依赖的头文件）
namespace db {
  struct conn_config_t;
  class pg_conn_t;
  class query_result_t;
  struct crud_result_t;
  class crud_ops_t;
  class timescale_ops_t;
  struct hypertable_config_t;
  class demo_model_t;
  class param_binder_t;
}

/* --------------------------------------------- */
/* DATABASE DEMO - 数据库演示程序
/* --------------------------------------------- */

namespace db
{

// 演示程序主类
class demo_t
{
public:
  inline demo_t()
    : config_ptr_(new conn_config_t())
  {
    config_ptr_->host = "localhost";
    config_ptr_->port = "5432";
    config_ptr_->database = "postgres";  // 使用 PostgreSQL 默认数据库
    config_ptr_->user = "postgres";
    config_ptr_->password = "";
  }

  inline ~demo_t()
  {
    delete config_ptr_;
  }

  // 运行演示
  int run_(int argc, char** argv);

private:
  // 演示函数
  void demo_connection_();
  void demo_crud_();
  void demo_timescale_();
  void demo_transaction_();

  // 辅助函数
  void print_result_(const query_result_t& _result);
  void print_crud_result_(const crud_result_t& _result);

  conn_config_t* config_ptr_;
};

// 内联函数实现
inline int demo_t::run_(int argc, char** argv)
{
  std::cout << "=== PostgreSQL + TimescaleDB C++ CRUD Demo ===" << std::endl;
  std::cout << std::endl;

  if (argc > 1) config_ptr_->host = argv[1];
  if (argc > 2) config_ptr_->port = argv[2];
  if (argc > 3) config_ptr_->database = argv[3];
  if (argc > 4) config_ptr_->user = argv[4];
  if (argc > 5) config_ptr_->password = argv[5];

  try
  {
    demo_connection_();
    demo_crud_();
    demo_timescale_();
    demo_transaction_();

    std::cout << "--- Model Operations Demo ---" << std::endl;
    auto conn = std::make_shared<pg_conn_t>(*config_ptr_);
    if (conn->is_connected_())
    {
      demo_model_t demo_model(conn);
      demo_model.init_schema_();
      demo_model.create_sample_data_();
      demo_model.demo_queries_();
      demo_model.demo_aggregations_();
      demo_model.demo_timescale_features_();
    }

    std::cout << std::endl << "=== All demos completed successfully ===" << std::endl;
    return 0;
  }
  catch (const std::exception& e)
  {
    std::cerr << "Error: " << e.what() << std::endl;
    return 1;
  }
}

inline void demo_t::demo_connection_()
{
  std::cout << "--- Connection Demo ---" << std::endl;
  pg_conn_t conn(*config_ptr_);
  if (!conn.is_connected_())
  {
    std::cerr << "Failed to connect: " << conn.error_message_() << std::endl;
    return;
  }
  std::cout << "Connected to: " << conn.database_name_() << std::endl;
  std::cout << "Server version: " << conn.server_version_() << std::endl;
  if (conn.ping_()) std::cout << "Ping successful" << std::endl;
  std::cout << std::endl;
}

inline void demo_t::demo_crud_()
{
  std::cout << "--- CRUD Operations Demo ---" << std::endl;
  auto conn = std::make_shared<pg_conn_t>(*config_ptr_);
  if (!conn->is_connected_()) { std::cerr << "Failed to connect" << std::endl; return; }
  crud_ops_t crud(conn);
  crud.execute_("DROP TABLE IF EXISTS test_table");
  crud.execute_("CREATE TABLE test_table (id SERIAL PRIMARY KEY, name VARCHAR(100), value INTEGER, created_at TIMESTAMP DEFAULT NOW())");
  param_binder_t params;
  params.add_string_("Test Item 1");
  params.add_int32_(100);
  crud_result_t insert_result = crud.insert_("test_table", {"name", "value"}, params);
  print_crud_result_(insert_result);
  query_result_t select_result = crud.select_("test_table");
  print_result_(select_result);
  std::vector<std::pair<std::string, param_value_t>> updates;
  updates.push_back({"value", 200});
  param_binder_t update_params;
  update_params.add_int32_(1);
  crud_result_t update_result = crud.update_("test_table", updates, "id = $1", update_params);
  print_crud_result_(update_result);
  param_binder_t delete_params;
  delete_params.add_int32_(0);
  crud_result_t delete_result = crud.delete_("test_table", "id > $1", delete_params);
  print_crud_result_(delete_result);
  std::cout << std::endl;
}

inline void demo_t::demo_timescale_()
{
  std::cout << "--- TimescaleDB Demo ---" << std::endl;
  auto conn = std::make_shared<pg_conn_t>(*config_ptr_);
  if (!conn->is_connected_()) { std::cerr << "Failed to connect" << std::endl; return; }
  timescale_ops_t ts(conn);
  crud_ops_t crud(conn);
  // 确保 TimescaleDB 扩展已启用
  crud.execute_("CREATE EXTENSION IF NOT EXISTS timescaledb CASCADE");
  crud.execute_("DROP TABLE IF EXISTS metrics");
  crud.execute_("CREATE TABLE metrics (time TIMESTAMP NOT NULL, device_id INTEGER, temperature DOUBLE PRECISION, humidity DOUBLE PRECISION)");
  hypertable_config_t ht_config;
  ht_config.time_column = "time";
  ht_config.chunk_time_interval = 86400;
  crud_result_t ht_result = ts.create_hypertable_("metrics", ht_config);
  print_crud_result_(ht_result);
  if (ht_result.success)
  {
    std::cout << "Hypertable created successfully" << std::endl;
    if (ts.is_hypertable_("metrics")) std::cout << "Confirmed: metrics is a hypertable" << std::endl;
    query_result_t chunks = ts.list_chunks_("metrics");
    std::cout << "Chunks: " << chunks.row_count_() << std::endl;
  }
  std::cout << std::endl;
}

inline void demo_t::demo_transaction_()
{
  std::cout << "--- Transaction Demo ---" << std::endl;
  auto conn = std::make_shared<pg_conn_t>(*config_ptr_);
  if (!conn->is_connected_()) { std::cerr << "Failed to connect" << std::endl; return; }
  crud_ops_t crud(conn);
  if (crud.begin_transaction_())
  {
    std::cout << "Transaction started" << std::endl;
    param_binder_t params;
    params.add_string_("Transaction Item");
    params.add_int32_(999);
    crud.insert_("test_table", {"name", "value"}, params);
    if (crud.commit_()) std::cout << "Transaction committed" << std::endl;
    else { std::cout << "Transaction commit failed" << std::endl; crud.rollback_(); }
  }
  std::cout << std::endl;
}

inline void demo_t::print_result_(const query_result_t& _result)
{
  if (!_result.is_valid_()) { std::cerr << "Query error: " << _result.error_message_() << std::endl; return; }
  std::cout << "Rows: " << _result.row_count_() << ", Columns: " << _result.column_count_() << std::endl;
  for (const auto& row : _result)
  {
    for (int i = 0; i < row.column_count_(); ++i)
    {
      if (i > 0) std::cout << " | ";
      auto val = row.get_string_(i);
      std::cout << (val ? *val : "NULL");
    }
    std::cout << std::endl;
  }
}

inline void demo_t::print_crud_result_(const crud_result_t& _result)
{
  if (_result.success)
  {
    std::cout << "Success: affected_rows=" << _result.affected_rows;
    if (_result.last_insert_id > 0) std::cout << ", last_insert_id=" << _result.last_insert_id;
    std::cout << std::endl;
  }
  else std::cerr << "Error: " << _result.error_message << std::endl;
}

} // namespace db

/* --------------------------------------------- */



#endif
