#include "decision_tree.h"

DecisionTree::DecisionTree(std::vector<Device*> devices)
  : Classifier(devices) 
{
  for(auto device: devices){
    device_map[device->device_name] = device;
  }
}

Device* DecisionTree::choose_device(Object* object) 
{
  // 分类器选择时, 需要上锁
  std::lock_guard<std::mutex> lock(mtx);

  if (!object->device_name.empty()) { // 显式指明了要访问哪个设备
    auto it = device_map.find(object->device_name);
    if(it == device_map.end()) {
      std::cerr << "DecisionTree::choose_device Error: 非法设备名, 不在 device_map 中, name:" << object->device_name << std::endl;
      exit(1);
    } else {
      return it->second;
    }
  }

  record(object);

  uint32_t dev_id = 0;
  // 检查高优先级任务
  if (object->priority == 1) { // 高优先级任务
    has_high_priority = true;
    return _devices[dev_id];
  }
  // 检查热点任务
  if (check_hotspot(object)) {
    has_hotspot = true; 
    if (object->size < io_size_threshold) { // 小 IO
      return _devices[dev_id];
    } else {
      dev_id = (dev_id+1 < _devices.size()) ? dev_id+1: _devices.size()-1;
      return _devices[dev_id];
    }
  }
  // 如果已经存在高优先级任务和热点任务, 则将优先级顺移
  if (has_high_priority) {
    dev_id = (dev_id+1 < _devices.size()) ? dev_id+1: _devices.size()-1;
  }
  if (has_hotspot) {
    dev_id = (dev_id+1 < _devices.size()) ? dev_id+1: _devices.size()-1;
  } 
  // 检查 IO 大小
  if (object->size < io_size_threshold) { // 小 IO
    return _devices[dev_id];
  } else { // 大 IO
    dev_id = (dev_id+1 < _devices.size()) ? dev_id+1: _devices.size()-1;
    return _devices[dev_id];
  }
}

void DecisionTree::record(Object* object) { // 基于 LRU 算法检查热点
  hotspot_checker.put(object->oid);
}

bool DecisionTree::check_hotspot(Object* object) {
  uint64_t cnt;
  if(hotspot_checker.get(object->oid, cnt) == -1){ // 找不到
    return false;
  }
  uint64_t hotspot_threshold = (object->size < io_size_threshold) ? hotspot_threshold1 : hotspot_threshold2;
  if(cnt < hotspot_threshold) {
    return false;
  }
  return true;
}