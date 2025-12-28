#include "../F504/f504timescale0v1.hh"

#include "f504timescale0v1.hh"
#include <sstream>

/* --------------------------------------------- */
/* TIMESCALEDB OPERATIONS IMPLEMENTATION - TimescaleDB操作实现
/* --------------------------------------------- */

namespace db
{

timescale_ops_t::timescale_ops_t(std::shared_ptr<pg_conn_t> _conn)
  : crud_(_conn)
{
}

timescale_ops_t::timescale_ops_t(pg_conn_t* _conn)
  : crud_(_conn)
{
}

crud_result_t timescale_ops_t::create_hypertable_(const std::string& _table,
                                                   const hypertable_config_t& _config)
{
  std::ostringstream oss;
  oss << "SELECT create_hypertable('" << _table << "', '"
      << _config.time_column << "'";

  if (_config.chunk_time_interval > 0)
  {
    oss << ", chunk_time_interval => INTERVAL '"
        << _config.chunk_time_interval << " seconds'";
  }

  if (!_config.partitioning_column.empty())
  {
    oss << ", partitioning_column => '" << _config.partitioning_column << "'";
  }

  oss << ")";

  return crud_.execute_(oss.str());
}

bool timescale_ops_t::is_hypertable_(const std::string& _table)
{
  std::ostringstream oss;
  oss << "SELECT COUNT(*) FROM timescaledb_information.hypertables "
      << "WHERE hypertable_name = '" << _table << "'";

  query_result_t result = crud_.query_(oss.str());
  if (result.is_valid_() && result.row_count_() > 0)
  {
    auto row = result.row_(0);
    auto count = row.get_int64_(0);
    return count.value_or(0) > 0;
  }

  return false;
}

crud_result_t timescale_ops_t::add_chunk_(const std::string& _table,
                                           const std::string& _chunk_name)
{
  std::ostringstream oss;
  oss << "SELECT add_chunk('" << _table << "', '" << _chunk_name << "')";
  return crud_.execute_(oss.str());
}

crud_result_t timescale_ops_t::compress_chunk_(const std::string& _chunk_name)
{
  std::ostringstream oss;
  oss << "SELECT compress_chunk('" << _chunk_name << "')";
  return crud_.execute_(oss.str());
}

crud_result_t timescale_ops_t::enable_compression_(const std::string& _table,
                                                     const compression_config_t& _config)
{
  std::ostringstream oss;
  oss << "ALTER TABLE " << _table << " SET (";
  oss << "timescaledb.compress, ";
  oss << "timescaledb.compress_segmentby = '";

  for (size_t i = 0; i < _config.compress_columns.size() &&
       i < static_cast<size_t>(_config.segment_by_columns); ++i)
  {
    if (i > 0) oss << ", ";
    oss << _config.compress_columns[i];
  }

  oss << "')";

  return crud_.execute_(oss.str());
}

crud_result_t timescale_ops_t::disable_compression_(const std::string& _table)
{
  std::ostringstream oss;
  oss << "ALTER TABLE " << _table << " SET (timescaledb.compress = false)";
  return crud_.execute_(oss.str());
}

query_result_t timescale_ops_t::list_chunks_(const std::string& _table)
{
  std::ostringstream oss;
  oss << "SELECT chunk_name, range_start, range_end "
      << "FROM timescaledb_information.chunks "
      << "WHERE hypertable_name = '" << _table << "' "
      << "ORDER BY range_start";

  return crud_.query_(oss.str());
}

crud_result_t timescale_ops_t::drop_chunks_(const std::string& _table,
                                              const std::string& _older_than)
{
  std::ostringstream oss;
  oss << "SELECT drop_chunks('" << _table << "', INTERVAL '" << _older_than << "')";
  return crud_.execute_(oss.str());
}

} // namespace db

/* --------------------------------------------- */


