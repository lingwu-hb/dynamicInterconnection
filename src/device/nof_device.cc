#include "nof_device.h"

static uint32_t g_io_align = 0x200;

static bool nvme_probe_cb(void* arg, spdk_nvme_transport_id const* trid, 
  spdk_nvme_ctrlr_opts* opts);
static void nvme_attach_cb(void* arg, spdk_nvme_transport_id const* trid,
   spdk_nvme_ctrlr* ctrlr, spdk_nvme_ctrlr_opts const* opts);
static void nvme_io_complete(void* arg, spdk_nvme_cpl const* cpl);
static void nvme_polling_qpair_disconnected_cb(spdk_nvme_qpair* qpair, void* arg);


NoFDevice::NoFDevice(const SingleDeviceConfig& config) : Device(config) {}

NoFDevice::~NoFDevice() {}

bool NoFDevice::open() 
{
  int rc = 0;

  // 初始化 dpdk
  std::promise<int> env_ret_promise;
  auto env_ret = env_ret_promise.get_future(); // get result across thread
  if (dpdk_init_thread_.joinable()){
    std::cerr << "dpdk init thread running, will join" << std::endl;
    join_env_thread();
  }
  env_exit_ = false; // reset exit flag
  dpdk_init_thread_ = std::thread { [this](std::promise<int>&& env_ret_p){
    spdk_env_opts env_opt;
    spdk_env_opts_init(&env_opt);
    int rc = spdk_env_init(&env_opt);
    if (rc < 0) {
      std::cerr << "failed to init env, please use root and alloc hugepages, rc " << rc << std::endl;
      env_ret_p.set_value(rc);
      return ;
    }
    spdk_unaffinitize_thread();
    env_ret_p.set_value(0);
    // env init succeed
    std::unique_lock<std::mutex> lock {dpdk_thread_mutex_};
    dpdk_thread_condv_.wait(lock, [this]() { return env_exit_; }); // wait for exit condv
    // env exit
    spdk_env_fini();
  }, std::move(env_ret_promise) };
  rc = env_ret.get();
  if (rc < 0) {
    join_env_thread();
    return false;
  }

  // 建联
  rc = init_connections();

  // 初始化轮询线程
  last_poll_ctrlr_time_ = std::chrono::steady_clock::now();
  polling_thread_ = std::thread(&NoFDevice::initiator_thread_process, this);

  if (rc < 0) {
    std::cerr << "failed to init connections" << std::endl;
    return false;
  }
  return true;
}

void NoFDevice::close()
{
  // Do Nothing
} 

void NoFDevice::join_env_thread()
{
  if(!dpdk_init_thread_.joinable()) return ;
  env_exit_ = true;
  dpdk_thread_condv_.notify_all();
  dpdk_init_thread_.join();
  return ;
}


bool NoFDevice::do_io(Object* object)
{
  off_t offset = cur_lba.fetch_add(object->size);
  if (static_cast<uint64_t>(offset) > device_config.size) {
    offset = 0;
    cur_lba = 0;
  }

  NoFOp* nofop = new NoFOp;
  nofop->offset_ = offset;
  nofop->len_ = object->size;
  nofop->buffer_ = spdk_dma_zmalloc(object->size, g_io_align, NULL);

  bool res = io_ring_queue_.push(nofop);
  if (!res) {
    std::cerr << "NoF Device do_io Failed, push io ring queue failed" << std::endl;
    exit(-1);
  }
  
  while(nofop->is_finished == false) {
    // waiting
  }

  num_cnt ++;
  bytes_cnt += object->size;
  spdk_dma_free(nofop->buffer_);
  return true;
}

void NoFDevice::initiator_thread_process()
{
  while(true) {
    poll_ctrlr();
    poll_submit_io();
    poll_io_completion();
  }
  return ;
}

void NoFDevice::poll_ctrlr() // heart beat: poll admin
{
  auto new_time = std::chrono::steady_clock::now();
  auto duration = new_time - last_poll_ctrlr_time_;
  auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(duration); // ms
  if (duration_ms.count() < 100) return ; // called every 100 ms
  last_poll_ctrlr_time_ = new_time;

  int rc = spdk_nvme_ctrlr_process_admin_completions(conn->ctrlr_);
  if (-ENXIO == rc) {
    std::cerr << "poll ctrlr failed with -ENXIO " << std::endl;
    exit(-1);
  } else if (rc < 0) {
    std::cerr << "poll ctrlr failed with unkown err rc " << rc << std::endl;
    exit(-1);
  } 
  return ;
}

void NoFDevice::poll_submit_io()
{
  NoFOp* nofop;
  while (io_ring_queue_.pop(nofop)) {
    submit_io(nofop);
  }
}

int NoFDevice::submit_io(NoFOp* nofop)
{
  int rc = 0;
  spdk_nvme_qpair* qpair = conn->qpairs_[0];
  uint32_t start_lba = nofop->offset_ / conn->ns_block_size_;
  uint32_t lba_count = nofop->len_ / conn->ns_block_size_;
  rc = spdk_nvme_ns_cmd_write(conn->ns_, qpair, nofop->buffer_,
                              start_lba, lba_count, nvme_io_complete, nofop, 0);

  if (0 == rc) {
    return 0; // submit suceess
  } else {
    std::cerr << "io submit spdk failed, rc " << rc << std::endl;
    std::cerr << "conn->ns_: " << conn->ns_ << ", qpair: " << qpair << ", buffer: " << nofop->buffer_ 
              << ", start_lba: " << start_lba << ", lba_count: " << lba_count << std::endl;
    std::cerr << "ns is active? " << spdk_nvme_ns_is_active(conn->ns_) << std::endl;
    std::cerr << "ctrlr is failed? " << spdk_nvme_ctrlr_is_failed(spdk_nvme_ns_get_ctrlr(conn->ns_)) << std::endl;
  }
  return 0;
}

void NoFDevice::poll_io_completion()
{
  int64_t rc = spdk_nvme_poll_group_process_completions(conn->poll_group_, 0, nvme_polling_qpair_disconnected_cb);
  if (rc < 0) {
    std::cerr << "failed polling poll group with rc " << rc << std::endl;
    exit(-1);
  }
}

int NoFDevice::init_connections()
{
  int rc = 0;
  // 解析地址
  std::string addr = device_config.addr;
  if (spdk_nvme_transport_id_parse(&trid, addr.c_str()) != 0) {
    std::cerr << "Parse nof addr config error: invalid transport id format: " << addr << std::endl;
    return -1;
  }
  conn = new NoFConn;
  conn->poll_group_ = spdk_nvme_poll_group_create(this, nullptr);
  if (nullptr == conn->poll_group_) {
    std::cerr << "failed to alloc poll group" << std::endl;
    exit(-1);
  }

  // 建立连接
  rc = spdk_nvme_probe(&trid, conn, nvme_probe_cb, nvme_attach_cb, nullptr);
  if (rc != 0) {
    std::cerr << "spdk nvme probe error when initializing: probe failed, rc " << rc << std::endl;
    exit(-1);
  }
  if (conn->ctrlr_ == nullptr) {
    std::cerr << "spdk nvme probe error when initializing: no ctrlr "<< std::endl;
    exit(-1);
  }
  attach_controller(conn);
  return 0;
}

void NoFDevice::attach_controller(NoFConn* conn)
{
  int rc = 0;
  struct spdk_nvme_io_qpair_opts qpair_opts;
  conn->ns_ = spdk_nvme_ctrlr_get_ns(conn->ctrlr_, 1);
  if (nullptr == conn->ns_) {
    std::cerr << "failed to get ns " << std::endl;
    spdk_nvme_detach(conn->ctrlr_);
    conn->ctrlr_ = nullptr;
    exit(-1);
  }
  conn->ns_size_       = spdk_nvme_ns_get_size(conn->ns_);
  conn->ns_block_num_  = spdk_nvme_ns_get_num_sectors(conn->ns_);
  conn->ns_block_size_ = spdk_nvme_ns_get_sector_size(conn->ns_);
  conn->max_xfer_size_ = spdk_nvme_ctrlr_get_max_xfer_size(conn->ctrlr_);

  spdk_nvme_ctrlr_get_default_io_qpair_opts(conn->ctrlr_, &qpair_opts, sizeof(qpair_opts));
  qpair_opts.create_only = true;
  qpair_opts.async_mode = true;
  qpair_opts.io_queue_size = qpair_opts.io_queue_size;
  qpair_opts.io_queue_requests = 32768;

  int alloc_qpair_num = 1;
  for (int i = 0; i < alloc_qpair_num; ++i) {
    spdk_nvme_qpair* qpair = spdk_nvme_ctrlr_alloc_io_qpair(conn->ctrlr_, &qpair_opts, sizeof(qpair_opts));
    if (!qpair) {
      std::cerr << "failed to alloc qpair, qpair allocated " << i << std::endl;
      break;
    }
    rc = spdk_nvme_poll_group_add(conn->poll_group_, qpair);
    if (0 != rc) {
      std::cerr << "failed to add qpair to group, rc " << rc << ", qpair allocated" << i << std::endl;
      spdk_nvme_ctrlr_free_io_qpair(qpair);
      break;
    }
    rc = spdk_nvme_ctrlr_connect_io_qpair(conn->ctrlr_, qpair); 
    if (0 != rc) {
      std::cerr << "failed to connect qpair, rc" << rc << ", qpair allocated " << i << std::endl;
      spdk_nvme_ctrlr_free_io_qpair(qpair);
      break;
    }
    conn->qpairs_.push_back(qpair);
  }

  if (conn->qpairs_.size() != static_cast<size_t>(alloc_qpair_num)) {
    std::cerr << "failed to connect " << std::endl;
    for (auto qpair : conn->qpairs_) {
      spdk_nvme_ctrlr_free_io_qpair(qpair);
    }
    conn->qpairs_.clear();
    spdk_nvme_detach(conn->ctrlr_);
    conn->ns_ = nullptr;
    conn->ctrlr_ = nullptr;
    return ;
  }

  // connect success
  conn->num_qpair_ = static_cast<uint16_t>(conn->qpairs_.size());
}

bool nvme_probe_cb(void* arg, spdk_nvme_transport_id const* trid, spdk_nvme_ctrlr_opts* opts)
{
  // std::cout << "probe nvme with traddr " << trid->traddr << " subnqn " << trid->subnqn << std::endl;
  return true;
}

void nvme_attach_cb(void* arg, spdk_nvme_transport_id const* trid,
                    spdk_nvme_ctrlr* ctrlr, spdk_nvme_ctrlr_opts const* opts)
{
  assert(ctrlr);
  NoFConn* conn = reinterpret_cast<NoFConn*>(arg);
  conn->ctrlr_ = ctrlr;
  return ;
}

void nvme_io_complete(void* arg, spdk_nvme_cpl const* cpl)
{
  auto nofop = reinterpret_cast<NoFOp*>(arg);
  if (spdk_nvme_cpl_is_error(cpl)) {
    std::cerr << "nvme io failed with sct " << cpl->status.sct << " sc " << cpl->status.sc << std::endl;
    exit(-1);
  } else {
    nofop->cb(); // finish 
  }
  return ;
}

void nvme_polling_qpair_disconnected_cb(spdk_nvme_qpair* qpair, void* arg)
{
  std::cerr << "qpair " << reinterpret_cast<uintptr_t>(qpair) << " disconnected when polling group" << std::endl;
  std::cerr << "qpair failure reason " << spdk_nvme_qpair_get_failure_reason(qpair) << std::endl;
  return ;
}
