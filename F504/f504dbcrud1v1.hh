#ifndef F504DBCRUD1V1_HH
#define F504DBCRUD1V1_HH

#include "../F504/f504dbcrud0v1.hh"

#include <cstdlib>
#include <cstddef>
#include "f504dbcrud0v1.hh"
#include "f504dbconn0v1.hh"
#include <string>
#include <vector>

/* --------------------------------------------- */
/* DATABASE CRUD OPERATIONS - 数据库CRUD操作
/* --------------------------------------------- */

namespace db
{

// CRUD 操作类
class crud_ops_t
{
public:
  explicit crud_ops_t(std::shared_ptr<pg_conn_t> _conn);
  explicit crud_ops_t(pg_conn_t* _conn);

  // 执行查询（返回结果）
  query_result_t query_(const std::string& _sql);
  query_result_t query_(const std::string& _sql, const param_binder_t& _params);

  // 执行命令（不返回结果）
  crud_result_t execute_(const std::string& _sql);
  crud_result_t execute_(const std::string& _sql, const param_binder_t& _params);

  // INSERT 操作
  crud_result_t insert_(const std::string& _table,
                        const std::vector<std::string>& _columns,
                        const std::vector<param_value_t>& _values);

  crud_result_t insert_(const std::string& _table,
                        const std::vector<std::string>& _columns,
                        const param_binder_t& _params);

  // SELECT 操作
  query_result_t select_(const std::string& _table,
                         const std::vector<std::string>& _columns = {},
                         const std::string& _where = "",
                         const param_binder_t& _where_params = param_binder_t());

  // UPDATE 操作
  crud_result_t update_(const std::string& _table,
                        const std::vector<std::pair<std::string, param_value_t>>& _set_values,
                        const std::string& _where = "",
                        const param_binder_t& _where_params = param_binder_t());

  // DELETE 操作
  crud_result_t delete_(const std::string& _table,
                        const std::string& _where = "",
                        const param_binder_t& _where_params = param_binder_t());

  // 事务管理
  bool begin_transaction_();
  bool commit_();
  bool rollback_();
  bool in_transaction_() const;

  // 获取最后插入的 ID（需要表有 SERIAL/BIGSERIAL 主键）
  int64_t last_insert_id_(const std::string& _table, const std::string& _id_column = "id");

  // 获取底层连接（用于需要直接访问连接的场景）
  pg_conn_t* raw_conn_() const { return raw_conn_ptr_; }
  std::shared_ptr<pg_conn_t> conn_() const { return conn_ptr_; }

private:
  std::shared_ptr<pg_conn_t> conn_ptr_;
  pg_conn_t* raw_conn_ptr_;
  bool owns_conn_;

  std::string build_insert_sql_(const std::string& _table,
                                 const std::vector<std::string>& _columns) const;
  std::string build_select_sql_(const std::string& _table,
                                 const std::vector<std::string>& _columns,
                                 const std::string& _where) const;
  std::string build_update_sql_(const std::string& _table,
                                 const std::vector<std::pair<std::string, param_value_t>>& _set_values,
                                 const std::string& _where) const;
  std::string build_delete_sql_(const std::string& _table,
                                 const std::string& _where) const;
};

} // namespace db

/* --------------------------------------------- */



#endif
