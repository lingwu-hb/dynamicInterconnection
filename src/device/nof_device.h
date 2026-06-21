#pragma once

#include <iostream>
#include <cstdint>
#include <string>
#include <sstream>
#include <atomic>
#include <list>
#include <vector>
#include <map>
#include <unordered_map>
#include <deque>
#include <thread>
#include <mutex> /* only used in initialization */
#include <condition_variable>
#include <future>
#include <functional>
#include <chrono>
#include <cassert>

#include <spdk/nvme.h>
#include <spdk/env.h>
#include <spdk/version.h>
#include "device.h"
#include "common/object.h"
#include "config/device_config.h"

#include <boost/lockfree/queue.hpp>

#define NOF_IO_RING_SIZE 128

struct NoFConn {
  spdk_nvme_transport_id trid_;
  spdk_nvme_ctrlr* ctrlr_ = nullptr;
  std::vector<spdk_nvme_qpair*> qpairs_;
  spdk_nvme_ns* ns_ = nullptr;
  spdk_nvme_probe_ctx* probe_ctx_ = nullptr;
  spdk_nvme_poll_group* poll_group_ = nullptr;
  
  uint16_t num_qpair_        = 0;
  uint16_t qpair_cur_        = 0;
  uint64_t ns_size_          = 0;
  uint64_t ns_block_num_     = 0;
  uint32_t ns_block_size_    = 0;
  uint32_t max_xfer_size_    = 0;
};

struct NoFOp {
  uint64_t offset_;
  uint32_t len_;
  void* buffer_;

  std::atomic<bool> is_finished{false};
  void cb() {
    is_finished = true;
  }
};

class NoFDevice : public Device {
public:
  NoFDevice(const SingleDeviceConfig& config);
  ~NoFDevice();

  bool open() override;
  void close() override;
  bool do_io(Object* object) override;

private:
  int init_connections();
  void attach_controller(NoFConn* conn);

  void join_env_thread();
  void initiator_thread_process();
  void poll_ctrlr();
  void poll_submit_io();
  void poll_io_completion();

  int submit_io(NoFOp* nofo);

  std::thread polling_thread_;
  std::thread dpdk_init_thread_;
  std::mutex dpdk_thread_mutex_;
  std::condition_variable dpdk_thread_condv_;
  
  std::mutex init_mutex_;
  bool running_ = false;
  bool stopped_ = false;
  bool env_exit_ = false;

  boost::lockfree::queue<NoFOp*, boost::lockfree::capacity<NOF_IO_RING_SIZE>> io_ring_queue_; // submit queue

  struct spdk_nvme_transport_id trid;
  NoFConn* conn;

  std::chrono::steady_clock::time_point last_poll_ctrlr_time_;

  std::atomic<uint64_t> cur_lba{0};
};
