#include "../F504/f504dbcrud2v1.hh"

#include "f504dbcrud2v1.hh"
#include <sstream>

/* --------------------------------------------- */
/* ADVANCED CRUD OPERATIONS IMPLEMENTATION - 高级CRUD操作实现
/* --------------------------------------------- */

namespace db
{

// batch_ops_t 实现
batch_ops_t::batch_ops_t(crud_ops_t& _crud)
  : crud_(_crud)
{
}

crud_result_t batch_ops_t::batch_insert_(const std::string& _table,
                                          const std::vector<std::string>& _columns,
                                          const std::vector<std::vector<param_value_t>>& _rows)
{
  if (_rows.empty())
  {
    crud_result_t result;
    result.error_message = "No rows to insert";
    return result;
  }

  if (!crud_.begin_transaction_())
  {
    crud_result_t result;
    result.error_message = "Failed to begin transaction";
    return result;
  }

  crud_result_t total_result;
  total_result.success = true;

  for (const auto& row : _rows)
  {
    if (row.size() != _columns.size())
    {
      crud_.rollback_();
      total_result.success = false;
      total_result.error_message = "Row size mismatch";
      return total_result;
    }

    param_binder_t params;
    for (const auto& val : row)
    {
      params.add_(val);
    }

    crud_result_t result = crud_.insert_(_table, _columns, params);
    if (!result.success)
    {
      crud_.rollback_();
      return result;
    }

    total_result.affected_rows += result.affected_rows;
  }

  if (!crud_.commit_())
  {
    total_result.success = false;
    total_result.error_message = "Failed to commit transaction";
  }

  return total_result;
}

crud_result_t batch_ops_t::batch_update_(const std::string& _table,
                                          const std::string& _where_column,
                                          const std::vector<std::pair<param_value_t, std::vector<std::pair<std::string, param_value_t>>>>& _updates)
{
  if (_updates.empty())
  {
    crud_result_t result;
    result.error_message = "No updates to perform";
    return result;
  }

  if (!crud_.begin_transaction_())
  {
    crud_result_t result;
    result.error_message = "Failed to begin transaction";
    return result;
  }

  crud_result_t total_result;
  total_result.success = true;

  for (const auto& update : _updates)
  {
    std::vector<std::pair<std::string, param_value_t>> set_values = update.second;
    param_binder_t params;

    for (const auto& pair : set_values)
    {
      params.add_(pair.second);
    }
    params.add_(update.first);  // WHERE 条件值

    std::ostringstream where_oss;
    where_oss << _where_column << " = $" << (set_values.size() + 1);

    crud_result_t result = crud_.update_(_table, set_values, where_oss.str(), params);
    if (!result.success)
    {
      crud_.rollback_();
      return result;
    }

    total_result.affected_rows += result.affected_rows;
  }

  if (!crud_.commit_())
  {
    total_result.success = false;
    total_result.error_message = "Failed to commit transaction";
  }

  return total_result;
}

crud_result_t batch_ops_t::batch_delete_(const std::string& _table,
                                           const std::string& _where_column,
                                           const std::vector<param_value_t>& _values)
{
  if (_values.empty())
  {
    crud_result_t result;
    result.error_message = "No values to delete";
    return result;
  }

  if (!crud_.begin_transaction_())
  {
    crud_result_t result;
    result.error_message = "Failed to begin transaction";
    return result;
  }

  crud_result_t total_result;
  total_result.success = true;

  for (const auto& value : _values)
  {
    param_binder_t params;
    params.add_(value);

    std::ostringstream where_oss;
    where_oss << _where_column << " = $1";

    crud_result_t result = crud_.delete_(_table, where_oss.str(), params);
    if (!result.success)
    {
      crud_.rollback_();
      return result;
    }

    total_result.affected_rows += result.affected_rows;
  }

  if (!crud_.commit_())
  {
    total_result.success = false;
    total_result.error_message = "Failed to commit transaction";
  }

  return total_result;
}

// prepared_stmt_t 实现
prepared_stmt_t::prepared_stmt_t(crud_ops_t& _crud, const std::string& _name, const std::string& _sql)
  : crud_(_crud)
  , name_(_name)
  , sql_(_sql)
  , prepared_(false)
{
  // PostgreSQL 使用 PREPARE 语句
  std::ostringstream oss;
  oss << "PREPARE " << name_ << " AS " << sql_;

  crud_result_t result = crud_.execute_(oss.str());
  prepared_ = result.success;
}

prepared_stmt_t::~prepared_stmt_t()
{
  if (prepared_)
  {
    deallocate_();
  }
}

query_result_t prepared_stmt_t::execute_(const param_binder_t& _params)
{
  if (!prepared_)
  {
    return query_result_t();
  }

  std::ostringstream oss;
  oss << "EXECUTE " << name_ << "(";

  for (int i = 0; i < _params.count_(); ++i)
  {
    if (i > 0) oss << ", ";
    oss << "$" << (i + 1);
  }
  oss << ")";

  // 简化实现：直接执行，实际应该使用参数绑定
  return crud_.query_(oss.str());
}

crud_result_t prepared_stmt_t::execute_update_(const param_binder_t& _params)
{
  if (!prepared_)
  {
    crud_result_t result;
    result.error_message = "Statement not prepared";
    return result;
  }

  std::ostringstream oss;
  oss << "EXECUTE " << name_;

  // 简化实现
  return crud_.execute_(oss.str());
}

bool prepared_stmt_t::deallocate_()
{
  if (!prepared_)
  {
    return false;
  }

  std::ostringstream oss;
  oss << "DEALLOCATE " << name_;

  crud_result_t result = crud_.execute_(oss.str());
  if (result.success)
  {
    prepared_ = false;
  }

  return result.success;
}

} // namespace db

/* --------------------------------------------- */


