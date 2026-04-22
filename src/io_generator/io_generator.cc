#include "io_generator.h"


IOGenerator::IOGenerator(const SingleWorkloadConfig& config) 
  : workload_config(config)
{
  rng = std::mt19937(rd()); // rng 初始化
  ratio_dist = std::uniform_real_distribution<>(0, 1); // 随机 (0,1) 的范围
  oid_dis = std::uniform_int_distribution<uint64_t>(0, 10000000);
  hotspot_oid = oid_dis(rng);
}


void IOGenerator::init() // 初始化 timer
{
  start_time = std::chrono::steady_clock::now();
}

uint64_t IOGenerator::generate_oid()
{
  if (workload_config.hotspot) {
    if (ratio_dist(rng) < 0.8) {
      // std::cout<<"hotspot oid: " << hotspot_oid <<std::endl;
      return hotspot_oid;  // 使用一开始准备的热点 oid
    } else {
      return oid_dis(rng); // 随机一个 oid
    }
  } else {
    return oid_dis(rng); // 随机一个 oid
  }
}

size_t IOGenerator::generate_io_size()
{
  return workload_config.size;
}

OpCode IOGenerator::generate_read_flag() 
{
  OpCode op_code;
  if (workload_config.rw_type == "read") {
    op_code = OpCode::Read;
  } else if (workload_config.rw_type == "write") {
    op_code = OpCode::Write;
  } else if (workload_config.rw_type == "read_write") { //生成 0~1 的随机数，用于生成读写操作
    if (ratio_dist(rng) < workload_config.read_ratio ) {
      op_code = OpCode::Read;
    } else {
      op_code = OpCode::Write;
    }
  } else {
    std::cerr << "invalid workload config io mode: " << workload_config.rw_type << std::endl;
    exit(1);
  }
  return op_code;
}

int IOGenerator::generate_object(Object *object) {
  std::chrono::time_point<std::chrono::steady_clock> current_time = std::chrono::steady_clock::now();
  uint64_t duration = std::chrono::duration_cast<std::chrono::milliseconds>(current_time - start_time).count(); // 单位 ms
  // 检查时间
  if (workload_config.type == "fixed") { // 显式指明访问哪些设备, 有多段时间
    while(cur_idx < workload_config.times.size() && duration-pre_time > workload_config.times[cur_idx]) {
      pre_time += workload_config.times[cur_idx];
      cur_idx ++;
    }
    if(cur_idx >= workload_config.times.size()) { // 所有测试已结束
      return -1; 
    } 
    object->device_name = workload_config.devices[cur_idx];  // 为 Object 显式设置 device
  } else { // 动态 IO 路径选择
    if(duration > workload_config.times[0]) {
      return -1;
    }
    object->device_name = ""; // 由动态算法选择
  }
  // 生成配置
  object->oid    = generate_oid();
  object->size   = generate_io_size();
  object->opcode = generate_read_flag();
  object->priority = workload_config.priority;
  return 0;
}