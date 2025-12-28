#ifndef F504TIMESCALE2V1_HH
#define F504TIMESCALE2V1_HH

#include "../F504/f504timescale1v1.hh"

struct time_series_point_t;
struct metric_t;
struct sample_t;
struct time_range_t;

#include <cstdlib>
#include <cstddef>
#include "f504timescale1v1.hh"
#include <chrono>
#include <string>
#include <map>

/* --------------------------------------------- */
/* TIMESCALEDB DATA MODELS - TimescaleDB数据模型
/* --------------------------------------------- */

namespace db
{

// 时序数据点
struct time_series_point_t
{
  std::chrono::system_clock::time_point time;
  std::string device_id;
  double value;
  std::map<std::string, std::string> tags;  // 标签

  time_series_point_t()
    : value(0.0)
  {}
};

// 指标数据
struct metric_t
{
  int64_t id;
  std::chrono::system_clock::time_point time;
  std::string metric_name;
  std::string device_id;
  double value;
  std::map<std::string, std::string> metadata;

  metric_t()
    : id(0)
    , value(0.0)
  {}
};

// 采样数据
struct sample_t
{
  std::chrono::system_clock::time_point time;
  std::string sensor_id;
  double temperature;
  double humidity;
  double pressure;
  std::string location;

  sample_t()
    : temperature(0.0)
    , humidity(0.0)
    , pressure(0.0)
  {}
};

// 时间范围查询
struct time_range_t
{
  std::chrono::system_clock::time_point start;
  std::chrono::system_clock::time_point end;

  time_range_t()
  {
    end = std::chrono::system_clock::now();
    start = end - std::chrono::hours(24);  // 默认最近24小时
  }
};

} // namespace db

/* --------------------------------------------- */



#endif
