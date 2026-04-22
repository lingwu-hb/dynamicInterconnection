#include <iostream>
#include <fstream>
#include <vector>
#include <thread>
#include <chrono>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <sys/stat.h>
#include <atomic>
#include "config/workload_config.h"
#include "config/device_config.h"
#include "classifier/decision_tree.h"
#include "io_generator/io_generator.h"
#include "device/device.h"
#include "device/device_factory.h"
#include <infiniband/verbs.h>

class SingleWorkloadTest {
public:
  SingleWorkloadTest(Classifier* classifier_, SingleWorkloadConfig config_, std::vector<Device*>& devices_)
    : config(config_), classifier(classifier_), done(new std::atomic<bool>(false)), total_iops(new std::atomic<uint64_t>(0))
  {
    for(auto device: devices_) {
      devices_stats[device->device_name] = new std::atomic<uint64_t>(0);
    }
  }

  ~SingleWorkloadTest() {
    for(auto& pair: devices_stats) {
      delete pair.second;
    }
    delete io_generator;
    delete done;
    delete total_iops;
  }

  void run_workload(){
    // 初始化
    io_generator = new IOGenerator(config);
    io_generator->init();
    // 创建 object, 只使用一个 object，反复利用
    Object* object = new Object();
    // 执行压测
    while(true) {
      if(io_generator->generate_object(object) == -1) { // 返回 -1, 表示已经到预定时间, 结束测试运行
        break;
      } else {
        Device* device = classifier->choose_device(object);
        // 执行 io
        device->do_io(object);
        // 统计信息
        (*total_iops) += 1;
        (*devices_stats[device->device_name]) += 1;
      }
    }
    delete object;
    done->store(true);
  }

  bool finished(){
    return done->load();
  }

  void print_status(){
    std::cout << "Workload [" << config.name << "] Status:" << std::endl;
    uint64_t iops = total_iops->exchange(0);
    std::cout << "Total IOPS : " << iops;
    for(auto& pair: devices_stats) {
      iops = pair.second->exchange(0);
      std::cout<< ", " << pair.first << " IOPS : " << iops;
    }
    std::cout<<'\n';
  }

private:
  Classifier* classifier;
  SingleWorkloadConfig config;
  std::atomic<bool>* done;
  IOGenerator* io_generator;

  // 统计相关内容
  std::atomic<uint64_t>* total_iops;
  std::unordered_map<std::string, std::atomic<uint64_t>*> devices_stats;
};

class PerfTest {
public:
  PerfTest(const WorkloadConfig& config_, std::vector<Device*>& devices_)
    : config(config_), devices(devices_) {}

  void run() {
    // 创建全局的分流器. 分流器相当于空间分配器, 负责 LBA 分配和分流, 
    Classifier* classifier = new DecisionTree(devices);
    
    // 为每个 workload 创建一个 SingleWorkloadTest，以及运行的线程
    for (int i = 0; i < config.workloads.size(); ++i) {
      SingleWorkloadTest* single_test = new SingleWorkloadTest(classifier, config.workloads[i], devices);
      total_tests.emplace_back(single_test);
      total_threads.emplace_back(&SingleWorkloadTest::run_workload, total_tests[i]);
    }
    // 每 s 打印一次统计信息, 并检查所有 workload 是否运行完成
    while (true) {
      int done_threads_num = 0;
      for (auto single_test : total_tests) {
        if(single_test->finished()){
          done_threads_num++;
        }
      }
      if (done_threads_num == config.workloads.size()) {
        break;
      }
      print_status(); //打印每 s 信息
      std::this_thread::sleep_for(std::chrono::seconds(1));// 休眠1s
    }
    // join 所有 run_workload 子线程
    for (auto& single_thread : total_threads) {
      single_thread.join();
    }
    delete classifier;
  }

  void print_status() {
    // 打印负载信息
    for (auto& workload_test: total_tests) {
      workload_test->print_status();
    }
    // 打印设备统计信息
    for (auto device: devices) {
      device->print_status();
    }
  }
private:
  WorkloadConfig config;
  std::vector<Device*> devices;
  std::vector<SingleWorkloadTest*> total_tests;
  std::vector<std::thread> total_threads;
};

int main(int argc, char* argv[]) {
  if (argc != 3) {
    std::cerr << "用法: " 
              << argv[0] << " <workload 配置文件> <device 配置文件>" << std::endl;
    return 1;
  }

  // 初始化 RDMA verb 库
  int rc = ibv_fork_init();
  if (rc)
  {
    std::cerr<<"ibv_for_init failed\n";
    exit(-1);
  }

  std::string workload_file(argv[1]);
  std::string device_file(argv[2]);

  WorkloadConfig workload_config(workload_file);
  DeviceConfig device_config(device_file);
  std::vector<Device*> devices = DeviceFactory::CreateDevice(device_config);
  for(auto device: devices) {
    if(!device->open()) {
      std::cerr<< "无法打开设备" <<device->device_config.name << std::endl;
    }
  }

  std::cout<< ">>>> test start <<<<"<<std::endl;

  PerfTest perf_test(workload_config, devices);
  perf_test.run();

  std::cout<< ">>>> test end <<<<"<<std::endl;
  for(auto device: devices) {
    device->close();
  }
  return 0;
}

// g++ -std=c++11 -pthread stress_test.cpp -o stress_test
// 在 build 目录下:
// ./performance_test ./config/dynamic_path_selection.txt ./config/multi_io_path.json