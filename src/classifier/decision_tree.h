#pragma once

#include "classifier.h"
#include "common/object.h"
#include "hotspot/lru_checker.h"
#include <mutex>

/*
 分类依据
 Level 0: 高优先级任务, 热点小 IO
 Level 1: 热点大 IO
 Level 2: 非热点小 IO
 Level 3: 非热点大 IO
 不存在热点时, 优先级依次上移动
*/
class DecisionTree : public Classifier {
public:
  DecisionTree(std::vector<Device*> devices);
  Device* choose_device(Object* object) override ;

private:
  std::mutex mtx; // 执行锁

  void record(Object* object);  //记录热点
  bool check_hotspot(Object* object); // 检查是否为热点

  std::unordered_map<std::string, Device*> device_map;

  const size_t io_size_threshold = 131072;  // 128K
  const uint64_t hotspot_threshold1 = 100000; // 100K
  const uint64_t hotspot_threshold2 = 10000; // 10K
  bool has_high_priority = false;
  bool has_hotspot = false;
  LRUChecker hotspot_checker = LRUChecker(200000); // 200K
};