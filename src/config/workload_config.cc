#include "workload_config.h"
#include "common/json.h"

using namespace xuranus::minijson;

WorkloadConfig::WorkloadConfig(const std::string& filepath)
{
  parse_file(filepath);
}

void WorkloadConfig::parse_file(const std::string& filepath) 
{
  std::ifstream json_file(filepath);
  if (!json_file.is_open()) {
    std:: cerr << "WorkloadConfig::parse_file error, failed to open json file: " << filepath << std::endl;
  }
  std::stringstream buffer;
  buffer << json_file.rdbuf();

  JsonElement total_element = JsonParser(buffer.str()).Parse();
  JsonObject workloads_object = total_element.AsJsonObject();

  std::cout<<">>>> workload config <<<<"<<std::endl;
  for(JsonElement workload_element : workloads_object["workloads"].AsJsonArray()) {
    JsonObject workload_object = workload_element.AsJsonObject();
    SingleWorkloadConfig single_workload;
    if(workload_object.find("name") != workload_object.end()) {
      single_workload.name = workload_object["name"].AsString();
      std::cout << "workload name: " << single_workload.name << std::endl;
    } else {
      std::cerr << "解析配置错误, 缺少负载名称" << std::endl;
      exit(-1);
    }
    if(workload_object.find("type") != workload_object.end()) {
      single_workload.type = workload_object["type"].AsString();
      std::cout << "- type: " << single_workload.type << std::endl;
    } else {
      std::cerr << "解析配置错误, 缺少负载类型" << std::endl;
      exit(-1);
    }
    
    if(workload_object.find("threads") != workload_object.end()) {
      single_workload.threads = workload_object["threads"].AsLongInt();
      std::cout << "- threads: " << single_workload.threads << std::endl;
    }
    if(workload_object.find("size") != workload_object.end()) {
      single_workload.size = workload_object["size"].AsLongInt();
      std::cout << "- size: " << single_workload.size << std::endl;
    }
    if(workload_object.find("rw_type") != workload_object.end()) {
      single_workload.rw_type = workload_object["rw_type"].AsString();
      std::cout << "- rw_type: " << single_workload.rw_type << std::endl;
    }
    if(workload_object.find("hotspot") != workload_object.end()) {
      single_workload.hotspot = workload_object["hotspot"].AsBool();
      std::cout << "- hotspot: " << single_workload.hotspot << std::endl;
    }
    if(workload_object.find("priority") != workload_object.end()) {
      single_workload.priority = workload_object["priority"].AsLongInt();
      std::cout << "- priority: " << single_workload.priority << std::endl;
    }

    if(single_workload.type == "fixed") {
      if(workload_object.find("devices") != workload_object.end()) {
        for(JsonElement device_element: workload_object["devices"].AsJsonArray()) {
          JsonObject device_object = device_element.ToJsonObject();
          single_workload.times.push_back(device_object["time"].AsLongInt() * 1000);  // 以 ms 为单位
          single_workload.devices.push_back(device_object["name"].AsString());
          std::cout <<"    - device " << single_workload.times.size() << ": " 
                    << single_workload.times.back()/1000 << ", "
                    << single_workload.devices.back() << std::endl;
        }
      } else {
        std::cerr << "解析配置错误, 采用 fixed 负载类型, 但是缺少指明具体的 devices" << std::endl;
        exit(-1);
      }
    } else if (single_workload.type == "dynamic") {
      if(workload_object.find("time") != workload_object.end()) {
        single_workload.times.push_back(workload_object["time"].AsLongInt() * 1000); // 以 ms 为单位
        std::cout <<"- time: " << single_workload.times.back()/1000 << std::endl;
      } else {
        std::cerr << "解析配置错误, 采用 fixed 负载类型, 但是没有指明运行时间" << std::endl;
        exit(-1);
      }
    } else {
      std::cerr << "解析配置错误, 非法负载类型" << single_workload.type << std::endl;
      exit(-1);
    }

    workloads.push_back(single_workload);
  }

  validate();
}

void WorkloadConfig::validate() 
{
  for (auto workload : workloads) {
    // 检查 workload name
    if(workloads_map.find(workload.name) != workloads_map.end()) {
      std::cerr << "负载名称重复"
                << ", name: " << workload.name << std::endl;
      exit(1);
    } else {
      workloads_map[workload.name] = workload;
    }
    // 检查负载类型
    // fixed : 由负载显式指明要访问那些设备
    // dynamic : 由动态选路算法, 智能选择设备
    if(workload.type != "fixed" && workload.type != "dynamic") {
      std::cerr << "非法负载类型"
                << ", workload name: " << workload.name
                << ", workload type: " << workload.type << std::endl;
      exit(1);
    } 
    // 检查 workload thread
    if(workload.threads == 0) {
      std::cerr << "非法线程数量: 线程数量不能为 0"
                << ", workload name: " << workload.name
                << ", threads: " << workload.threads << std::endl;
      exit(1);  
    }
    else if(workload.threads > 1) {
      std::cerr << "非法线程数量: 不支持线程数量超过 1"
                << ", workload name: " << workload.name
                << ", threads: " << workload.threads << std::endl;
      exit(1);
    }
    // 检查负载大小
    if(workload.size > 262144) {
      std::cerr << "非法 IO 大小: IO 大小不能超过 256KiB" 
                << ", workload name: " << workload.name
                << ", io size: " << workload.size << std::endl;
      exit(1);
    }
    // 检查负载读写类型
    if(workload.rw_type != "read" && workload.rw_type != "write" && workload.rw_type != "read_write") {
      std::cerr << "非法读写类型"
                << ", workload name: " << workload.name
                << ", read wirte type: " << workload.rw_type << std::endl;
      exit(1);
    }
    // 检查读写比率
    if(workload.rw_type == "read_write" && (workload.read_ratio < 0 || workload.read_ratio > 1)) {
      std::cerr << "非法读写比例: 必须在0到1之间"
                << ", workload name: " << workload.name
                << ", read_radio: " << workload.read_ratio << std::endl;
      exit(1);
    }
    // 检查优先级
    if(workload.priority > 1) {
      std::cerr << "非法优先级类型: 只支持 0(低优先级) 1(高优先级)"
                << ", workload name: " << workload.name
                << ", priority: " << workload.priority << std::endl;
      exit(1);
    }
    // 检查设备
    if(workload.type == "fixed") {
      if(workload.devices.empty()) {
        std::cerr << "非法设备类型: workload 类型为 fixed, 但是没有指示 device"
                  << ", workload name: " << workload.name
                  << ", device empty " << std::endl;
        exit(1);
      }
    }
  }
  return ;
}