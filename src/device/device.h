#pragma once
#include <atomic>
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include "config/device_config.h"
#include "common/object.h"

// 设备的抽象基类
class Device {
public:
  SingleDeviceConfig device_config;
  std::string device_name;
  uint64_t total_size;
  std::atomic<uint64_t> num_cnt;
  std::atomic<uint64_t> bytes_cnt;

  Device(const SingleDeviceConfig& config) 
    : device_config(config), device_name(config.name), total_size(config.size),
      num_cnt(0), bytes_cnt(0) {}

  virtual bool open() = 0 ;
  virtual void close() = 0 ;
  virtual bool do_io(Object* object) = 0 ;
  void print_status() {
    uint64_t iops = num_cnt.exchange(0);
    uint64_t bytes = bytes_cnt.exchange(0);
    std::cout << "Device [" << device_config.name << "] Status: " << std::endl;

    std::cout << "IOPS : " << iops << ", "
              << "Bandwidth (MB/s) : " << bytes/1024/1024 << std::endl;
  }
};