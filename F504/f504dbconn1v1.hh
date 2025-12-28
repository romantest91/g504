#ifndef F504DBCONN1V1_HH
#define F504DBCONN1V1_HH

#include "../F504/f504dbconn0v1.hh"

#include <cstdlib>
#include <cstddef>
#include "f504dbconn0v1.hh"
#include <sstream>

/* --------------------------------------------- */
/* DATABASE CONNECTION MANAGEMENT - 数据库连接管理
/* --------------------------------------------- */

namespace db
{

// 连接管理工具函数
inline bool test_connection_(const conn_config_t& _config)
{
  pg_conn_t conn(_config);
  return conn.is_connected_() && conn.ping_();
}

inline std::string get_server_info_(pg_conn_t* _conn)
{
  if (!_conn || !_conn->is_connected_())
  {
    return "";
  }

  std::ostringstream oss;
  oss << "Database: " << _conn->database_name_()
      << ", Version: " << _conn->server_version_();
  return oss.str();
}

} // namespace db

/* --------------------------------------------- */



#endif
