#pragma once

#include <vector>
#include <chrono>
#include <random>
#include <cstring>
#include <sys/stat.h>
#include <atomic>
#include <algorithm>
#include "config/workload_config.h"
#include "common/object.h"

class IOGenerator {
public:
  IOGenerator(const SingleWorkloadConfig& cfg);

  void init();

  int generate_object(Object *object);

private:
  SingleWorkloadConfig workload_config;
  std::mt19937 rng;
  std::random_device rd;
  std::uniform_real_distribution<> ratio_dist;
  std::uniform_int_distribution<uint64_t> oid_dis;
  uint64_t hotspot_oid;

  // 用于记录时间
  uint64_t pre_time = 0;
  uint32_t cur_idx = 0;

  std::chrono::time_point<std::chrono::steady_clock> start_time;

  uint64_t generate_oid();
  size_t generate_io_size();
  OpCode generate_read_flag();
};