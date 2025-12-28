#include "../F504/f504dbcrud0v1.hh"

#include "f504dbcrud0v1.hh"
#include <cstring>
#include <sstream>
#include <iomanip>
#include <ctime>

/* --------------------------------------------- */
/* DATABASE CRUD IMPLEMENTATION - 数据库CRUD实现
/* --------------------------------------------- */

namespace db
{

// query_row_t 实现
query_row_t::query_row_t(PGresult* _result, int _row_index)
  : result_(_result)
  , row_index_(_row_index)
{
}

int query_row_t::find_column_(const std::string& _col_name) const
{
  if (result_ == nullptr)
  {
    return -1;
  }

  int col_count = PQnfields(result_);
  for (int i = 0; i < col_count; ++i)
  {
    if (PQfname(result_, i) && _col_name == PQfname(result_, i))
    {
      return i;
    }
  }
  return -1;
}

std::optional<std::string> query_row_t::get_string_(int _col) const
{
  if (result_ == nullptr || _col < 0 || _col >= PQnfields(result_))
  {
    return std::nullopt;
  }

  if (PQgetisnull(result_, row_index_, _col))
  {
    return std::nullopt;
  }

  const char* value = PQgetvalue(result_, row_index_, _col);
  return value ? std::make_optional<std::string>(value) : std::nullopt;
}

std::optional<std::string> query_row_t::get_string_(const std::string& _col_name) const
{
  int col = find_column_(_col_name);
  return col >= 0 ? get_string_(col) : std::nullopt;
}

std::optional<int32_t> query_row_t::get_int32_(int _col) const
{
  auto str = get_string_(_col);
  if (!str)
  {
    return std::nullopt;
  }

  try
  {
    return std::stoi(*str);
  }
  catch (...)
  {
    return std::nullopt;
  }
}

std::optional<int32_t> query_row_t::get_int32_(const std::string& _col_name) const
{
  int col = find_column_(_col_name);
  return col >= 0 ? get_int32_(col) : std::nullopt;
}

std::optional<int64_t> query_row_t::get_int64_(int _col) const
{
  auto str = get_string_(_col);
  if (!str)
  {
    return std::nullopt;
  }

  try
  {
    return std::stoll(*str);
  }
  catch (...)
  {
    return std::nullopt;
  }
}

std::optional<int64_t> query_row_t::get_int64_(const std::string& _col_name) const
{
  int col = find_column_(_col_name);
  return col >= 0 ? get_int64_(col) : std::nullopt;
}

std::optional<double> query_row_t::get_double_(int _col) const
{
  auto str = get_string_(_col);
  if (!str)
  {
    return std::nullopt;
  }

  try
  {
    return std::stod(*str);
  }
  catch (...)
  {
    return std::nullopt;
  }
}

std::optional<double> query_row_t::get_double_(const std::string& _col_name) const
{
  int col = find_column_(_col_name);
  return col >= 0 ? get_double_(col) : std::nullopt;
}

std::optional<bool> query_row_t::get_bool_(int _col) const
{
  auto str = get_string_(_col);
  if (!str)
  {
    return std::nullopt;
  }

  return (*str == "t" || *str == "true" || *str == "1");
}

std::optional<bool> query_row_t::get_bool_(const std::string& _col_name) const
{
  int col = find_column_(_col_name);
  return col >= 0 ? get_bool_(col) : std::nullopt;
}

std::optional<std::chrono::system_clock::time_point> query_row_t::get_timestamp_(int _col) const
{
  auto str = get_string_(_col);
  if (!str)
  {
    return std::nullopt;
  }

  // PostgreSQL timestamp format: YYYY-MM-DD HH:MM:SS[.fraction]
  std::tm tm = {};
  std::istringstream iss(*str);
  iss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");

  if (iss.fail())
  {
    return std::nullopt;
  }

  auto time = std::mktime(&tm);
  return std::chrono::system_clock::from_time_t(time);
}

std::optional<std::chrono::system_clock::time_point> query_row_t::get_timestamp_(const std::string& _col_name) const
{
  int col = find_column_(_col_name);
  return col >= 0 ? get_timestamp_(col) : std::nullopt;
}

bool query_row_t::is_null_(int _col) const
{
  if (result_ == nullptr || _col < 0 || _col >= PQnfields(result_))
  {
    return true;
  }
  return PQgetisnull(result_, row_index_, _col) != 0;
}

bool query_row_t::is_null_(const std::string& _col_name) const
{
  int col = find_column_(_col_name);
  return col >= 0 ? is_null_(col) : true;
}

int query_row_t::column_count_() const
{
  return result_ ? PQnfields(result_) : 0;
}

std::string query_row_t::column_name_(int _col) const
{
  if (result_ == nullptr || _col < 0 || _col >= PQnfields(result_))
  {
    return "";
  }
  const char* name = PQfname(result_, _col);
  return name ? name : "";
}

// query_result_t 实现
query_result_t::query_result_t()
  : result_(nullptr)
  , owns_result_(false)
{
}

query_result_t::query_result_t(PGresult* _result)
  : result_(_result)
  , owns_result_(true)
{
}

query_result_t::~query_result_t()
{
  if (result_ && owns_result_)
  {
    PQclear(result_);
  }
}

query_result_t::query_result_t(query_result_t&& _other) noexcept
  : result_(_other.result_)
  , owns_result_(_other.owns_result_)
{
  _other.result_ = nullptr;
  _other.owns_result_ = false;
}

query_result_t& query_result_t::operator=(query_result_t&& _other) noexcept
{
  if (this != &_other)
  {
    if (result_ && owns_result_)
    {
      PQclear(result_);
    }
    result_ = _other.result_;
    owns_result_ = _other.owns_result_;
    _other.result_ = nullptr;
    _other.owns_result_ = false;
  }
  return *this;
}

bool query_result_t::is_valid_() const
{
  return result_ != nullptr && PQresultStatus(result_) == PGRES_TUPLES_OK;
}

bool query_result_t::has_error_() const
{
  if (result_ == nullptr)
  {
    return true;
  }
  ExecStatusType status = PQresultStatus(result_);
  return status != PGRES_TUPLES_OK && status != PGRES_COMMAND_OK;
}

std::string query_result_t::error_message_() const
{
  if (result_ == nullptr)
  {
    return "Null result";
  }
  const char* err = PQresultErrorMessage(result_);
  return err ? err : "";
}

int query_result_t::row_count_() const
{
  return result_ ? PQntuples(result_) : 0;
}

int query_result_t::column_count_() const
{
  return result_ ? PQnfields(result_) : 0;
}

std::string query_result_t::column_name_(int _col) const
{
  if (result_ == nullptr || _col < 0 || _col >= PQnfields(result_))
  {
    return "";
  }
  const char* name = PQfname(result_, _col);
  return name ? name : "";
}

query_row_t query_result_t::row_(int _index) const
{
  return query_row_t(result_, _index);
}

// 迭代器实现
query_result_t::iterator::iterator(const query_result_t* _result, int _index)
  : result_(_result)
  , index_(_index)
{
}

query_row_t query_result_t::iterator::operator*() const
{
  return result_->row_(index_);
}

query_result_t::iterator& query_result_t::iterator::operator++()
{
  ++index_;
  return *this;
}

bool query_result_t::iterator::operator!=(const iterator& _other) const
{
  return result_ != _other.result_ || index_ != _other.index_;
}

query_result_t::iterator query_result_t::begin() const
{
  return iterator(this, 0);
}

query_result_t::iterator query_result_t::end() const
{
  return iterator(this, row_count_());
}

// param_binder_t 实现
param_binder_t::param_binder_t()
{
}

void param_binder_t::add_(const param_value_t& _value)
{
  std::visit([this](auto&& arg) {
    using T = std::decay_t<decltype(arg)>;
    if constexpr (std::is_same_v<T, std::nullptr_t>)
    {
      add_null_();
    }
    else if constexpr (std::is_same_v<T, bool>)
    {
      add_bool_(arg);
    }
    else if constexpr (std::is_same_v<T, int32_t>)
    {
      add_int32_(arg);
    }
    else if constexpr (std::is_same_v<T, int64_t>)
    {
      add_int64_(arg);
    }
    else if constexpr (std::is_same_v<T, double>)
    {
      add_double_(arg);
    }
    else if constexpr (std::is_same_v<T, std::string>)
    {
      add_string_(arg);
    }
    else if constexpr (std::is_same_v<T, std::chrono::system_clock::time_point>)
    {
      add_timestamp_(arg);
    }
  }, _value);
}

void param_binder_t::add_null_()
{
  value_strings_.emplace_back();
  values_data_.push_back(nullptr);
  lengths_data_.push_back(0);
  formats_data_.push_back(0);
}

void param_binder_t::add_bool_(bool _value)
{
  value_strings_.push_back(_value ? "t" : "f");
  values_data_.push_back(value_strings_.back().c_str());
  lengths_data_.push_back(1);
  formats_data_.push_back(0);  // text format
}

void param_binder_t::add_int32_(int32_t _value)
{
  value_strings_.push_back(std::to_string(_value));
  values_data_.push_back(value_strings_.back().c_str());
  lengths_data_.push_back(value_strings_.back().length());
  formats_data_.push_back(0);
}

void param_binder_t::add_int64_(int64_t _value)
{
  value_strings_.push_back(std::to_string(_value));
  values_data_.push_back(value_strings_.back().c_str());
  lengths_data_.push_back(value_strings_.back().length());
  formats_data_.push_back(0);
}

void param_binder_t::add_double_(double _value)
{
  value_strings_.push_back(std::to_string(_value));
  values_data_.push_back(value_strings_.back().c_str());
  lengths_data_.push_back(value_strings_.back().length());
  formats_data_.push_back(0);
}

void param_binder_t::add_string_(const std::string& _value)
{
  value_strings_.push_back(_value);
  values_data_.push_back(value_strings_.back().c_str());
  lengths_data_.push_back(_value.length());
  formats_data_.push_back(0);
}

void param_binder_t::add_timestamp_(const std::chrono::system_clock::time_point& _value)
{
  auto time_t = std::chrono::system_clock::to_time_t(_value);
  std::tm* tm = std::gmtime(&time_t);

  std::ostringstream oss;
  oss << std::put_time(tm, "%Y-%m-%d %H:%M:%S");

  value_strings_.push_back(oss.str());
  values_data_.push_back(value_strings_.back().c_str());
  lengths_data_.push_back(value_strings_.back().length());
  formats_data_.push_back(0);
}

const char* const* param_binder_t::values_() const
{
  return values_data_.empty() ? nullptr : values_data_.data();
}

const int* param_binder_t::lengths_() const
{
  return lengths_data_.empty() ? nullptr : lengths_data_.data();
}

const int* param_binder_t::formats_() const
{
  return formats_data_.empty() ? nullptr : formats_data_.data();
}

int param_binder_t::count_() const
{
  return values_data_.size();
}

void param_binder_t::clear_()
{
  value_strings_.clear();
  values_data_.clear();
  lengths_data_.clear();
  formats_data_.clear();
}

} // namespace db

/* --------------------------------------------- */


