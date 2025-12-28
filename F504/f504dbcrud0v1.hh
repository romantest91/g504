#ifndef F504DBCRUD0V1_HH
#define F504DBCRUD0V1_HH

#include "../F504/f504dbconn1v1.hh"

struct crud_result_t;

#include <cstdlib>
#include <cstddef>
#include <string>
#include <vector>
#include <memory>
#include <variant>
#include <optional>
#include <chrono>
#include <libpq-fe.h>

/* --------------------------------------------- */
/* DATABASE CRUD TYPES - 数据库CRUD类型
/* --------------------------------------------- */

namespace db
{

// 参数类型
using param_value_t = std::variant<
  std::nullptr_t,
  bool,
  int32_t,
  int64_t,
  double,
  std::string,
  std::chrono::system_clock::time_point
>;

// 查询结果行
class query_row_t
{
public:
  query_row_t(PGresult* _result, int _row_index);

  // 获取字段值
  std::optional<std::string> get_string_(int _col) const;
  std::optional<std::string> get_string_(const std::string& _col_name) const;
  std::optional<int32_t> get_int32_(int _col) const;
  std::optional<int32_t> get_int32_(const std::string& _col_name) const;
  std::optional<int64_t> get_int64_(int _col) const;
  std::optional<int64_t> get_int64_(const std::string& _col_name) const;
  std::optional<double> get_double_(int _col) const;
  std::optional<double> get_double_(const std::string& _col_name) const;
  std::optional<bool> get_bool_(int _col) const;
  std::optional<bool> get_bool_(const std::string& _col_name) const;
  std::optional<std::chrono::system_clock::time_point> get_timestamp_(int _col) const;
  std::optional<std::chrono::system_clock::time_point> get_timestamp_(const std::string& _col_name) const;

  // 检查是否为 NULL
  bool is_null_(int _col) const;
  bool is_null_(const std::string& _col_name) const;

  // 获取字段数量
  int column_count_() const;

  // 获取列名
  std::string column_name_(int _col) const;

private:
  PGresult* result_;
  int row_index_;

  int find_column_(const std::string& _col_name) const;
};

// 查询结果
class query_result_t
{
public:
  query_result_t();
  explicit query_result_t(PGresult* _result);
  ~query_result_t();

  // 禁止拷贝
  query_result_t(const query_result_t&) = delete;
  query_result_t& operator=(const query_result_t&) = delete;

  // 允许移动
  query_result_t(query_result_t&& _other) noexcept;
  query_result_t& operator=(query_result_t&& _other) noexcept;

  // 状态检查
  bool is_valid_() const;
  bool has_error_() const;
  std::string error_message_() const;

  // 结果信息
  int row_count_() const;
  int column_count_() const;
  std::string column_name_(int _col) const;

  // 访问行
  query_row_t row_(int _index) const;

  // 迭代器支持
  class iterator
  {
  public:
    iterator(const query_result_t* _result, int _index);
    query_row_t operator*() const;
    iterator& operator++();
    bool operator!=(const iterator& _other) const;

  private:
    const query_result_t* result_;
    int index_;
  };

  iterator begin() const;
  iterator end() const;

  // 获取底层结果
  PGresult* raw_() const { return result_; }

private:
  PGresult* result_;
  bool owns_result_;
};

// 参数绑定器
class param_binder_t
{
public:
  param_binder_t();

  // 添加参数
  void add_(const param_value_t& _value);
  void add_null_();
  void add_bool_(bool _value);
  void add_int32_(int32_t _value);
  void add_int64_(int64_t _value);
  void add_double_(double _value);
  void add_string_(const std::string& _value);
  void add_timestamp_(const std::chrono::system_clock::time_point& _value);

  // 获取参数数组（用于 PQexecParams）
  const char* const* values_() const;
  const int* lengths_() const;
  const int* formats_() const;
  int count_() const;

  // 清空
  void clear_();

private:
  std::vector<std::string> value_strings_;
  std::vector<const char*> values_data_;
  std::vector<int> lengths_data_;
  std::vector<int> formats_data_;
};

// CRUD 操作结果
struct crud_result_t
{
  bool success;
  std::string error_message;
  int64_t affected_rows;
  int64_t last_insert_id;  // 对于 INSERT 操作

  crud_result_t()
    : success(false)
    , affected_rows(0)
    , last_insert_id(0)
  {}
};

} // namespace db

/* --------------------------------------------- */



#endif
