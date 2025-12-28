#ifndef F504DBCRUD2V1_HH
#define F504DBCRUD2V1_HH

#include "../F504/f504dbcrud1v1.hh"

#include <cstdlib>
#include <cstddef>
#include "f504dbcrud1v1.hh"
#include <vector>

/* --------------------------------------------- */
/* ADVANCED CRUD OPERATIONS - 高级CRUD操作
/* --------------------------------------------- */

namespace db
{

// 批量操作
class batch_ops_t
{
public:
  explicit batch_ops_t(crud_ops_t& _crud);

  // 批量插入
  crud_result_t batch_insert_(const std::string& _table,
                               const std::vector<std::string>& _columns,
                               const std::vector<std::vector<param_value_t>>& _rows);

  // 批量更新
  crud_result_t batch_update_(const std::string& _table,
                               const std::string& _where_column,
                               const std::vector<std::pair<param_value_t, std::vector<std::pair<std::string, param_value_t>>>>& _updates);

  // 批量删除
  crud_result_t batch_delete_(const std::string& _table,
                               const std::string& _where_column,
                               const std::vector<param_value_t>& _values);

private:
  crud_ops_t& crud_;
};

// 预编译语句管理
class prepared_stmt_t
{
public:
  prepared_stmt_t(crud_ops_t& _crud, const std::string& _name, const std::string& _sql);
  ~prepared_stmt_t();

  query_result_t execute_(const param_binder_t& _params);
  crud_result_t execute_update_(const param_binder_t& _params);

  bool deallocate_();

private:
  crud_ops_t& crud_;
  std::string name_;
  std::string sql_;
  bool prepared_;
};

} // namespace db

/* --------------------------------------------- */



#endif
