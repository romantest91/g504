#ifndef F504DBCONN0V1_HH
#define F504DBCONN0V1_HH

struct conn_config_t;
struct conn_info_t;
struct pool_config_t;

#include <cstdlib>
#include <cstddef>
#include <string>
#include <memory>
#include <vector>
#include <chrono>
#include <mutex>
#include <libpq-fe.h>

/* --------------------------------------------- */
/* DATABASE CONNECTION TYPES - 数据库连接类型
/* --------------------------------------------- */

namespace db
{

// 连接状态
enum class conn_status_e
{
  DISCONNECTED,  // 未连接
  CONNECTING,    // 连接中
  CONNECTED,     // 已连接
  ERROR          // 错误状态
};

// 连接配置
struct conn_config_t
{
  std::string host;           // 主机地址
  std::string port;           // 端口号
  std::string database;       // 数据库名
  std::string user;           // 用户名
  std::string password;       // 密码
  std::string options;        // 额外选项
  int connect_timeout;        // 连接超时（秒）
  int keepalive_idle;         // Keepalive idle 时间（秒）
  int keepalive_interval;     // Keepalive 间隔（秒）
  int keepalive_count;        // Keepalive 计数

  conn_config_t()
    : host("localhost")
    , port("5432")
    , database("postgres")
    , user("postgres")
    , password("")
    , options("")
    , connect_timeout(10)
    , keepalive_idle(600)
    , keepalive_interval(10)
    , keepalive_count(3)
  {}
};

// 连接信息
struct conn_info_t
{
  conn_status_e status;
  std::string error_message;
  std::chrono::system_clock::time_point connected_at;
  std::chrono::system_clock::time_point last_used;
  int transaction_depth;      // 事务嵌套深度

  conn_info_t()
    : status(conn_status_e::DISCONNECTED)
    , transaction_depth(0)
  {}
};

// PostgreSQL 连接包装类
class pg_conn_t
{
public:
  pg_conn_t();
  explicit pg_conn_t(const conn_config_t& _config);
  ~pg_conn_t();

  // 禁止拷贝
  pg_conn_t(const pg_conn_t&) = delete;
  pg_conn_t& operator=(const pg_conn_t&) = delete;

  // 允许移动
  pg_conn_t(pg_conn_t&& _other) noexcept;
  pg_conn_t& operator=(pg_conn_t&& _other) noexcept;

  // 连接管理
  bool connect_(const conn_config_t& _config);
  bool connect_();  // 使用默认配置
  void disconnect_();
  bool reconnect_();
  bool is_connected_() const;

  // 连接信息
  conn_status_e status_() const { return info_data_.status; }
  const std::string& error_message_() const { return info_data_.error_message; }
  const conn_info_t& info_() const { return info_data_; }

  // 获取底层连接
  PGconn* raw_() const { return conn_ptr_; }

  // 健康检查
  bool ping_();

  // 执行简单查询（无结果）
  bool execute_(const std::string& _sql);

  // 获取服务器版本
  int server_version_() const;

  // 获取数据库名
  std::string database_name_() const;

  // 更新最后使用时间
  void touch_();

private:
  PGconn* conn_ptr_;
  conn_config_t config_;
  conn_info_t info_data_;

  void update_status_();
  std::string build_conn_string_() const;
};

// 连接池配置
struct pool_config_t
{
  size_t min_size;            // 最小连接数
  size_t max_size;            // 最大连接数
  std::chrono::seconds idle_timeout;  // 空闲超时
  std::chrono::seconds max_lifetime;  // 最大生存时间
  conn_config_t conn_config;  // 连接配置

  pool_config_t()
    : min_size(2)
    , max_size(10)
    , idle_timeout(std::chrono::seconds(300))
    , max_lifetime(std::chrono::hours(24))
  {}
};

// 连接池
class conn_pool_t
{
public:
  explicit conn_pool_t(const pool_config_t& _config);
  ~conn_pool_t();

  // 获取连接（从池中）
  std::shared_ptr<pg_conn_t> acquire_();

  // 释放连接（归还到池中）
  void release_(std::shared_ptr<pg_conn_t> _conn);

  // 池状态
  size_t size_() const;
  size_t available_() const;
  size_t active_() const;

  // 清理空闲连接
  void cleanup_idle_();

private:
  pool_config_t config_;
  std::vector<std::shared_ptr<pg_conn_t>> pool_;
  std::vector<std::shared_ptr<pg_conn_t>> active_conns_;
  mutable std::mutex mutex_;

  std::shared_ptr<pg_conn_t> create_connection_();
  void remove_connection_(std::shared_ptr<pg_conn_t> _conn);
};

} // namespace db

/* --------------------------------------------- */



#endif
