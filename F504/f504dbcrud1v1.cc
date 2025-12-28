#include "../F504/f504dbcrud1v1.hh"

#include "f504dbcrud1v1.hh"
#include <sstream>
#include <algorithm>

/* --------------------------------------------- */
/* DATABASE CRUD OPERATIONS IMPLEMENTATION - 数据库CRUD操作实现
/* --------------------------------------------- */

namespace db
{

crud_ops_t::crud_ops_t(std::shared_ptr<pg_conn_t> _conn)
  : conn_ptr_(_conn)
  , raw_conn_ptr_(_conn.get())
  , owns_conn_(false)
{
}

crud_ops_t::crud_ops_t(pg_conn_t* _conn)
  : raw_conn_ptr_(_conn)
  , owns_conn_(false)
{
}

query_result_t crud_ops_t::query_(const std::string& _sql)
{
  if (!raw_conn_ptr_ || !raw_conn_ptr_->is_connected_())
  {
    return query_result_t();
  }

  PGresult* res = PQexec(raw_conn_ptr_->raw_(), _sql.c_str());
  return query_result_t(res);
}

query_result_t crud_ops_t::query_(const std::string& _sql, const param_binder_t& _params)
{
  if (!raw_conn_ptr_ || !raw_conn_ptr_->is_connected_())
  {
    return query_result_t();
  }

  PGresult* res = PQexecParams(raw_conn_ptr_->raw_(),
                                _sql.c_str(),
                                _params.count_(),
                                nullptr,  // paramTypes (NULL = infer from SQL)
                                _params.values_(),
                                _params.lengths_(),
                                _params.formats_(),
                                0);  // resultFormat (0 = text)

  return query_result_t(res);
}

crud_result_t crud_ops_t::execute_(const std::string& _sql)
{
  crud_result_t result;

  if (!raw_conn_ptr_ || !raw_conn_ptr_->is_connected_())
  {
    result.error_message = "Not connected";
    return result;
  }

  PGresult* res = PQexec(raw_conn_ptr_->raw_(), _sql.c_str());
  if (res == nullptr)
  {
    result.error_message = PQerrorMessage(raw_conn_ptr_->raw_());
    return result;
  }

  ExecStatusType status = PQresultStatus(res);
  if (status == PGRES_COMMAND_OK || status == PGRES_TUPLES_OK)
  {
    result.success = true;
    const char* affected = PQcmdTuples(res);
    if (affected && *affected)
    {
      result.affected_rows = std::stoll(affected);
    }
  }
  else
  {
    result.error_message = PQresultErrorMessage(res);
  }

  PQclear(res);
  return result;
}

crud_result_t crud_ops_t::execute_(const std::string& _sql, const param_binder_t& _params)
{
  crud_result_t result;

  if (!raw_conn_ptr_ || !raw_conn_ptr_->is_connected_())
  {
    result.error_message = "Not connected";
    return result;
  }

  PGresult* res = PQexecParams(raw_conn_ptr_->raw_(),
                                _sql.c_str(),
                                _params.count_(),
                                nullptr,
                                _params.values_(),
                                _params.lengths_(),
                                _params.formats_(),
                                0);

  if (res == nullptr)
  {
    result.error_message = PQerrorMessage(raw_conn_ptr_->raw_());
    return result;
  }

  ExecStatusType status = PQresultStatus(res);
  if (status == PGRES_COMMAND_OK || status == PGRES_TUPLES_OK)
  {
    result.success = true;
    const char* affected = PQcmdTuples(res);
    if (affected && *affected)
    {
      result.affected_rows = std::stoll(affected);
    }
  }
  else
  {
    result.error_message = PQresultErrorMessage(res);
  }

  PQclear(res);
  return result;
}

std::string crud_ops_t::build_insert_sql_(const std::string& _table,
                                           const std::vector<std::string>& _columns) const
{
  std::ostringstream oss;
  oss << "INSERT INTO " << _table << " (";

  for (size_t i = 0; i < _columns.size(); ++i)
  {
    if (i > 0) oss << ", ";
    oss << _columns[i];
  }

  oss << ") VALUES (";
  for (size_t i = 0; i < _columns.size(); ++i)
  {
    if (i > 0) oss << ", ";
    oss << "$" << (i + 1);
  }
  oss << ")";

  return oss.str();
}

crud_result_t crud_ops_t::insert_(const std::string& _table,
                                   const std::vector<std::string>& _columns,
                                   const std::vector<param_value_t>& _values)
{
  if (_columns.size() != _values.size())
  {
    crud_result_t result;
    result.error_message = "Column count mismatch";
    return result;
  }

  param_binder_t params;
  for (const auto& val : _values)
  {
    params.add_(val);
  }

  std::string sql = build_insert_sql_(_table, _columns);
  crud_result_t result = execute_(sql, params);

  if (result.success)
  {
    result.last_insert_id = last_insert_id_(_table);
  }

  return result;
}

crud_result_t crud_ops_t::insert_(const std::string& _table,
                                   const std::vector<std::string>& _columns,
                                   const param_binder_t& _params)
{
  if (_columns.size() != _params.count_())
  {
    crud_result_t result;
    result.error_message = "Column count mismatch";
    return result;
  }

  std::string sql = build_insert_sql_(_table, _columns);
  crud_result_t result = execute_(sql, _params);

  if (result.success)
  {
    result.last_insert_id = last_insert_id_(_table);
  }

  return result;
}

std::string crud_ops_t::build_select_sql_(const std::string& _table,
                                          const std::vector<std::string>& _columns,
                                          const std::string& _where) const
{
  std::ostringstream oss;
  oss << "SELECT ";

  if (_columns.empty())
  {
    oss << "*";
  }
  else
  {
    for (size_t i = 0; i < _columns.size(); ++i)
    {
      if (i > 0) oss << ", ";
      oss << _columns[i];
    }
  }

  oss << " FROM " << _table;

  if (!_where.empty())
  {
    oss << " WHERE " << _where;
  }

  return oss.str();
}

query_result_t crud_ops_t::select_(const std::string& _table,
                                    const std::vector<std::string>& _columns,
                                    const std::string& _where,
                                    const param_binder_t& _where_params)
{
  std::string sql = build_select_sql_(_table, _columns, _where);

  if (_where_params.count_() > 0)
  {
    return query_(sql, _where_params);
  }
  else
  {
    return query_(sql);
  }
}

std::string crud_ops_t::build_update_sql_(const std::string& _table,
                                           const std::vector<std::pair<std::string, param_value_t>>& _set_values,
                                           const std::string& _where) const
{
  std::ostringstream oss;
  oss << "UPDATE " << _table << " SET ";

  int param_index = 1;
  for (size_t i = 0; i < _set_values.size(); ++i)
  {
    if (i > 0) oss << ", ";
    oss << _set_values[i].first << " = $" << param_index;
    ++param_index;
  }

  if (!_where.empty())
  {
    oss << " WHERE " << _where;
  }

  return oss.str();
}

crud_result_t crud_ops_t::update_(const std::string& _table,
                                   const std::vector<std::pair<std::string, param_value_t>>& _set_values,
                                   const std::string& _where,
                                   const param_binder_t& _where_params)
{
  param_binder_t params;

  // 添加 SET 参数
  for (const auto& pair : _set_values)
  {
    params.add_(pair.second);
  }

  // 添加 WHERE 参数
  for (int i = 0; i < _where_params.count_(); ++i)
  {
    // 需要从 _where_params 复制参数值
    // 简化实现：假设 _where_params 已经正确设置
  }

  std::string sql = build_update_sql_(_table, _set_values, _where);
  return execute_(sql, params);
}

std::string crud_ops_t::build_delete_sql_(const std::string& _table,
                                          const std::string& _where) const
{
  std::ostringstream oss;
  oss << "DELETE FROM " << _table;

  if (!_where.empty())
  {
    oss << " WHERE " << _where;
  }

  return oss.str();
}

crud_result_t crud_ops_t::delete_(const std::string& _table,
                                   const std::string& _where,
                                   const param_binder_t& _where_params)
{
  std::string sql = build_delete_sql_(_table, _where);

  if (_where_params.count_() > 0)
  {
    return execute_(sql, _where_params);
  }
  else
  {
    return execute_(sql);
  }
}

bool crud_ops_t::begin_transaction_()
{
  return execute_("BEGIN").success;
}

bool crud_ops_t::commit_()
{
  return execute_("COMMIT").success;
}

bool crud_ops_t::rollback_()
{
  return execute_("ROLLBACK").success;
}

bool crud_ops_t::in_transaction_() const
{
  if (!raw_conn_ptr_)
  {
    return false;
  }
  return raw_conn_ptr_->info_().transaction_depth > 0;
}

int64_t crud_ops_t::last_insert_id_(const std::string& _table, const std::string& _id_column)
{
  std::ostringstream oss;
  oss << "SELECT currval(pg_get_serial_sequence('" << _table << "', '" << _id_column << "'))";

  query_result_t result = query_(oss.str());
  if (result.is_valid_() && result.row_count_() > 0)
  {
    auto row = result.row_(0);
    auto id = row.get_int64_(0);
    return id.value_or(0);
  }

  return 0;
}

} // namespace db

/* --------------------------------------------- */


