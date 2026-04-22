#include <fstream>
#include <sstream>

#include "device_config.h"
#include "common/json.h"

using namespace xuranus::minijson;

DeviceConfig::DeviceConfig(const std::string& filepath)
{
  parse_file(filepath);
}

void DeviceConfig::parse_file(const std::string& filepath) 
{
  std::ifstream json_file(filepath);
  if (!json_file.is_open()) {
    std:: cerr << "DeviceConfig::parse_file error, failed to open json file: " << filepath << std::endl;
  }
  std::stringstream buffer;
  buffer << json_file.rdbuf();

  JsonElement total_element = JsonParser(buffer.str()).Parse();
  JsonObject devices_object = total_element.AsJsonObject();

  std::cout<<">>>> device config <<<<"<<std::endl;
  for(JsonElement device_element : devices_object["devices"].AsJsonArray()) {
    JsonObject device_object = device_element.AsJsonObject();
    SingleDeviceConfig single_device;
    if(device_object.find("name") != device_object.end()) {
      single_device.name = device_object["name"].AsString();
      std::cout << "name: " << single_device.name << std::endl;
    } else {
      std::cerr << "解析配置错误, 缺少设备名称" << std::endl;
      exit(-1);
    }
    if(device_object.find("type") != device_object.end()) {
      single_device.type = device_object["type"].AsString();
      std::cout << "type: " << single_device.type << std::endl;
    } else {
      std::cerr << "解析配置错误, 缺少设备类型" << std::endl;
      exit(-1);
    }
    if(device_object.find("size") != device_object.end()) {
      single_device.size = device_object["size"].AsLongInt();
      std::cout << "size: " << single_device.size << std::endl;
    } else {
      std::cerr << "解析配置错误, 缺少设备大小" << std::endl;
      exit(-1);
    }
    if(device_object.find("path") != device_object.end()) {
      single_device.path = device_object["path"].AsString();
      std::cout << "path: " << single_device.path << std::endl;
    } else {
      std::cerr << "解析配置错误, 缺少设备路径" << std::endl;
      exit(-1);
    }
 
    if(device_object.find("addr") != device_object.end()) {
      single_device.addr = device_object["addr"].AsString();
      std::cout << "addr: " << single_device.addr << std::endl;
    }
    if(device_object.find("use_rdma") != device_object.end()) {
      single_device.use_rdma = device_object["use_rdma"].AsBool();
      std::cout << "use_rdma: " << single_device.use_rdma << std::endl;
    }
    if(device_object.find("traddr") != device_object.end()) {
      single_device.traddr = device_object["traddr"].AsString();
      std::cout << "traddr: " << single_device.traddr << std::endl;
    }
    if(device_object.find("trsvcid") != device_object.end()) {
      single_device.trsvcid = device_object["trsvcid"].AsString();
      std::cout << "trsvcid: " << single_device.trsvcid << std::endl;
    }
    if(device_object.find("subsysnqn") != device_object.end()) {
      single_device.subsysnqn = device_object["subsysnqn"].AsString();
      std::cout << "subsysnqn: " << single_device.subsysnqn << std::endl;
    }
    if(device_object.find("hostnqn") != device_object.end()) {
      single_device.hostnqn = device_object["hostnqn"].AsString();
      std::cout << "hostnqn: " << single_device.hostnqn << std::endl;
    }
    devices.push_back(single_device);
  }
  
  validate();
}

void DeviceConfig::validate()
{
  for(auto device: devices) {
    // 检查设备名称
    if(devices_map.find(device.name) != devices_map.end()) {
      std::cerr << "设备名称重复"
                << ", name: " << device.name << std::endl;
      exit(1);
    } else {
      devices_map[device.name] = device;
    }
    // 检查设备类型
    if(device.type != "local" && device.type != "nof" && device.type != "rpc") {
      std::cerr << "非法设备类型: 仅支持 local(本地块设备) nof(远端nof设备) rpc(远端rpc设备)"
                << ", device name: " << device.name
                << ", device type: " << device.type << std::endl;
      exit(1);
    }
  }
}