#include "../F504/f504timescale1v1.hh"

#include "f504timescale1v1.hh"
#include <sstream>

/* --------------------------------------------- */
/* TIMESCALEDB ADVANCED OPERATIONS IMPLEMENTATION - TimescaleDB高级操作实现
/* --------------------------------------------- */

namespace db
{

timescale_advanced_t::timescale_advanced_t(std::shared_ptr<pg_conn_t> _conn)
  : ts_ops_(_conn)
  , crud_(_conn)
{
}

timescale_advanced_t::timescale_advanced_t(pg_conn_t* _conn)
  : ts_ops_(_conn)
  , crud_(_conn)
{
}

crud_result_t timescale_advanced_t::create_continuous_aggregate_(const continuous_agg_config_t& _config)
{
  std::ostringstream oss;
  oss << "CREATE MATERIALIZED VIEW " << _config.view_name << " WITH (timescaledb.continuous) AS "
      << "SELECT " << _config.group_by_expr;

  if (!_config.aggregate_expr.empty())
  {
    oss << ", " << _config.aggregate_expr;
  }

  oss << " FROM " << _config.source_table;

  if (!_config.where_clause.empty())
  {
    oss << " WHERE " << _config.where_clause;
  }

  oss << " GROUP BY " << _config.group_by_expr;

  return crud_.execute_(oss.str());
}

crud_result_t timescale_advanced_t::drop_continuous_aggregate_(const std::string& _view_name)
{
  std::ostringstream oss;
  oss << "DROP MATERIALIZED VIEW IF EXISTS " << _view_name;
  return crud_.execute_(oss.str());
}

crud_result_t timescale_advanced_t::refresh_continuous_aggregate_(const std::string& _view_name,
                                                                     const std::string& _start_time,
                                                                     const std::string& _end_time)
{
  std::ostringstream oss;
  oss << "CALL refresh_continuous_aggregate('" << _view_name << "', "
      << "'" << _start_time << "', "
      << "'" << _end_time << "')";
  return crud_.execute_(oss.str());
}

crud_result_t timescale_advanced_t::add_retention_policy_(const retention_policy_config_t& _config)
{
  std::ostringstream oss;
  oss << "SELECT add_retention_policy('" << _config.table_name << "', "
      << "INTERVAL '" << _config.drop_after << "'";

  if (_config.if_not_exists)
  {
    oss << ", if_not_exists => true";
  }

  oss << ")";

  return crud_.execute_(oss.str());
}

crud_result_t timescale_advanced_t::remove_retention_policy_(const std::string& _table_name)
{
  std::ostringstream oss;
  oss << "SELECT remove_retention_policy('" << _table_name << "')";
  return crud_.execute_(oss.str());
}

crud_result_t timescale_advanced_t::attach_tier_(const std::string& _table_name,
                                                  const std::string& _tier_name)
{
  std::ostringstream oss;
  oss << "SELECT attach_tier('" << _table_name << "', '" << _tier_name << "')";
  return crud_.execute_(oss.str());
}

crud_result_t timescale_advanced_t::detach_tier_(const std::string& _table_name,
                                                  const std::string& _tier_name)
{
  std::ostringstream oss;
  oss << "SELECT detach_tier('" << _table_name << "', '" << _tier_name << "')";
  return crud_.execute_(oss.str());
}

query_result_t timescale_advanced_t::list_continuous_aggregates_()
{
  std::string sql = "SELECT view_name, view_definition "
                    "FROM timescaledb_information.continuous_aggregates";
  return crud_.query_(sql);
}

query_result_t timescale_advanced_t::list_retention_policies_()
{
  std::string sql = "SELECT hypertable_name, drop_after "
                    "FROM timescaledb_information.jobs "
                    "WHERE proc_name = 'policy_retention'";
  return crud_.query_(sql);
}

} // namespace db

/* --------------------------------------------- */


