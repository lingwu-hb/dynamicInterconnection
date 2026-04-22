#pragma once

#include <string>
#include <vector>
#include <unordered_map>

class SingleDeviceConfig {
public:
  std::string name;
  std::string type;
  std::string path;
  uint64_t    size;
  
  std::string addr;

  bool use_rdma = false;   // false: tcp; true: rdma
  std::string traddr;      // 目标 IP
  std::string trsvcid;     // TCP 端口号
  std::string subsysnqn;   // NQN 名称
  std::string hostnqn;     /* 本地主机的 NQN，
                          一般可以读取 /etc/nvme/hostnqn，
                          如果没有的话，可以设置为空字符串由nof-device自动生成 */
};

class DeviceConfig {
public:
  DeviceConfig(const std::string& filepath);
  std::vector<SingleDeviceConfig> devices;
  std::unordered_map<std::string, SingleDeviceConfig> devices_map;
  
private:
  void parse_file(const std::string& filepath);
  void validate();
};