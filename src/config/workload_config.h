#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <cstring>
#include <vector>
#include <unordered_map>


class SingleWorkloadConfig {
public:
  std::string name;
  std::string type;
  uint32_t threads = 1;
  size_t size = 4096;
  std::string rw_type = "write";
  float read_ratio = 0.7; // 默认读写比 7:3
  bool hotspot = false;
  uint32_t priority = 0;
  std::vector<uint64_t> times;
  std::vector<std::string> devices;
};

class WorkloadConfig {
public:
  WorkloadConfig(const std::string& filepath);
  std::vector<SingleWorkloadConfig> workloads;
  std::unordered_map<std::string, SingleWorkloadConfig> workloads_map;
  
private:
  void parse_file(const std::string& filepath);
  void validate();
};
    