#include "../F504/f504dbconn0v1.hh"

#include "f504dbconn0v1.hh"
#include <sstream>
#include <algorithm>

/* --------------------------------------------- */
/* DATABASE CONNECTION IMPLEMENTATION - 数据库连接实现
/* --------------------------------------------- */

namespace db
{

pg_conn_t::pg_conn_t()
  : conn_ptr_(nullptr)
{
}

pg_conn_t::pg_conn_t(const conn_config_t& _config)
  : conn_ptr_(nullptr)
  , config_(_config)
{
  connect_(_config);
}

pg_conn_t::~pg_conn_t()
{
  disconnect_();
}

pg_conn_t::pg_conn_t(pg_conn_t&& _other) noexcept
  : conn_ptr_(_other.conn_ptr_)
  , config_(std::move(_other.config_))
  , info_data_(std::move(_other.info_data_))
{
  _other.conn_ptr_ = nullptr;
  _other.info_data_.status = conn_status_e::DISCONNECTED;
}

pg_conn_t& pg_conn_t::operator=(pg_conn_t&& _other) noexcept
{
  if (this != &_other)
  {
    disconnect_();
    conn_ptr_ = _other.conn_ptr_;
    config_ = std::move(_other.config_);
    info_data_ = std::move(_other.info_data_);
    _other.conn_ptr_ = nullptr;
    _other.info_data_.status = conn_status_e::DISCONNECTED;
  }
  return *this;
}

std::string pg_conn_t::build_conn_string_() const
{
  std::ostringstream oss;
  oss << "host=" << config_.host
      << " port=" << config_.port
      << " dbname=" << config_.database
      << " user=" << config_.user;

  if (!config_.password.empty())
  {
    oss << " password=" << config_.password;
  }

  if (!config_.options.empty())
  {
    oss << " " << config_.options;
  }

  oss << " connect_timeout=" << config_.connect_timeout
      << " keepalives_idle=" << config_.keepalive_idle
      << " keepalives_interval=" << config_.keepalive_interval
      << " keepalives_count=" << config_.keepalive_count;

  return oss.str();
}

bool pg_conn_t::connect_(const conn_config_t& _config)
{
  config_ = _config;
  return connect_();
}

bool pg_conn_t::connect_()
{
  if (conn_ptr_ != nullptr)
  {
    disconnect_();
  }

  info_data_.status = conn_status_e::CONNECTING;
  std::string conn_string = build_conn_string_();

  conn_ptr_ = PQconnectdb(conn_string.c_str());

  if (conn_ptr_ == nullptr)
  {
    info_data_.status = conn_status_e::ERROR;
    info_data_.error_message = "Failed to allocate connection";
    return false;
  }

  update_status_();

  if (info_data_.status == conn_status_e::CONNECTED)
  {
    info_data_.connected_at = std::chrono::system_clock::now();
    info_data_.last_used = info_data_.connected_at;
    PQsetClientEncoding(conn_ptr_, "UTF8");
  }

  return info_data_.status == conn_status_e::CONNECTED;
}

void pg_conn_t::disconnect_()
{
  if (conn_ptr_ != nullptr)
  {
    PQfinish(conn_ptr_);
    conn_ptr_ = nullptr;
  }
  info_data_.status = conn_status_e::DISCONNECTED;
  info_data_.error_message.clear();
  info_data_.transaction_depth = 0;
}

bool pg_conn_t::reconnect_()
{
  disconnect_();
  return connect_();
}

bool pg_conn_t::is_connected_() const
{
  return conn_ptr_ != nullptr && info_data_.status == conn_status_e::CONNECTED;
}

void pg_conn_t::update_status_()
{
  if (conn_ptr_ == nullptr)
  {
    info_data_.status = conn_status_e::DISCONNECTED;
    return;
  }

  ConnStatusType pg_status = PQstatus(conn_ptr_);

  if (pg_status == CONNECTION_OK)
  {
    info_data_.status = conn_status_e::CONNECTED;
    info_data_.error_message.clear();
  }
  else
  {
    info_data_.status = conn_status_e::ERROR;
    const char* err_msg = PQerrorMessage(conn_ptr_);
    info_data_.error_message = err_msg ? err_msg : "Unknown connection error";
  }
}

bool pg_conn_t::ping_()
{
  if (!is_connected_())
  {
    return false;
  }

  PGresult* res = PQexec(conn_ptr_, "SELECT 1");
  if (res == nullptr)
  {
    update_status_();
    return false;
  }

  ExecStatusType status = PQresultStatus(res);
  PQclear(res);

  if (status == PGRES_TUPLES_OK || status == PGRES_COMMAND_OK)
  {
    touch_();
    return true;
  }

  update_status_();
  return false;
}

bool pg_conn_t::execute_(const std::string& _sql)
{
  if (!is_connected_())
  {
    return false;
  }

  PGresult* res = PQexec(conn_ptr_, _sql.c_str());
  if (res == nullptr)
  {
    update_status_();
    return false;
  }

  ExecStatusType status = PQresultStatus(res);
  PQclear(res);

  if (status == PGRES_COMMAND_OK || status == PGRES_TUPLES_OK)
  {
    touch_();
    return true;
  }

  update_status_();
  return false;
}

int pg_conn_t::server_version_() const
{
  if (conn_ptr_ == nullptr)
  {
    return 0;
  }
  return PQserverVersion(conn_ptr_);
}

std::string pg_conn_t::database_name_() const
{
  if (conn_ptr_ == nullptr)
  {
    return "";
  }
  const char* dbname = PQdb(conn_ptr_);
  return dbname ? dbname : "";
}

void pg_conn_t::touch_()
{
  info_data_.last_used = std::chrono::system_clock::now();
}

// 连接池实现
conn_pool_t::conn_pool_t(const pool_config_t& _config)
  : config_(_config)
{
  // 预创建最小连接数
  for (size_t i = 0; i < config_.min_size; ++i)
  {
    auto conn = create_connection_();
    if (conn && conn->is_connected_())
    {
      pool_.push_back(conn);
    }
  }
}

conn_pool_t::~conn_pool_t()
{
  std::lock_guard<std::mutex> lock(mutex_);
  pool_.clear();
  active_conns_.clear();
}

std::shared_ptr<pg_conn_t> conn_pool_t::acquire_()
{
  std::lock_guard<std::mutex> lock(mutex_);

  // 从池中获取可用连接
  auto it = std::find_if(pool_.begin(), pool_.end(),
    [](const std::shared_ptr<pg_conn_t>& conn) {
      return conn && conn->is_connected_() && conn->ping_();
    });

  if (it != pool_.end())
  {
    auto conn = *it;
    pool_.erase(it);
    active_conns_.push_back(conn);
    return conn;
  }

  // 池中没有可用连接，尝试创建新连接
  if (active_conns_.size() < config_.max_size)
  {
    auto conn = create_connection_();
    if (conn && conn->is_connected_())
    {
      active_conns_.push_back(conn);
      return conn;
    }
  }

  return nullptr;
}

void conn_pool_t::release_(std::shared_ptr<pg_conn_t> _conn)
{
  if (!_conn)
  {
    return;
  }

  std::lock_guard<std::mutex> lock(mutex_);

  // 从活跃连接中移除
  auto it = std::find(active_conns_.begin(), active_conns_.end(), _conn);
  if (it != active_conns_.end())
  {
    active_conns_.erase(it);
  }

  // 检查连接是否仍然有效
  if (_conn->is_connected_() && _conn->ping_())
  {
    // 检查是否超过最大池大小
    if (pool_.size() < config_.max_size)
    {
      pool_.push_back(_conn);
    }
  }
}

size_t conn_pool_t::size_() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return pool_.size() + active_conns_.size();
}

size_t conn_pool_t::available_() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return pool_.size();
}

size_t conn_pool_t::active_() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return active_conns_.size();
}

void conn_pool_t::cleanup_idle_()
{
  std::lock_guard<std::mutex> lock(mutex_);

  auto now = std::chrono::system_clock::now();
  auto it = pool_.begin();

  while (it != pool_.end())
  {
    auto conn = *it;
    if (!conn->is_connected_() || !conn->ping_())
    {
      it = pool_.erase(it);
      continue;
    }

    // 检查空闲超时
    auto last_used = conn->info_().last_used;
    auto idle_time = std::chrono::duration_cast<std::chrono::seconds>(now - last_used);

    if (idle_time > config_.idle_timeout && pool_.size() > config_.min_size)
    {
      it = pool_.erase(it);
      continue;
    }

    // 检查最大生存时间
    auto connected_at = conn->info_().connected_at;
    auto lifetime = std::chrono::duration_cast<std::chrono::seconds>(now - connected_at);

    if (lifetime > config_.max_lifetime)
    {
      it = pool_.erase(it);
      continue;
    }

    ++it;
  }
}

std::shared_ptr<pg_conn_t> conn_pool_t::create_connection_()
{
  auto conn = std::make_shared<pg_conn_t>(config_.conn_config);
  if (conn->is_connected_())
  {
    return conn;
  }
  return nullptr;
}

void conn_pool_t::remove_connection_(std::shared_ptr<pg_conn_t> _conn)
{
  // 已在 release_ 中处理
}

} // namespace db

/* --------------------------------------------- */


