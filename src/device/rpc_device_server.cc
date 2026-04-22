#include <gflags/gflags.h>
#include <brpc/server.h>
#include <brpc/rdma/rdma_helper.h>
#include <infiniband/verbs.h>

#include <thread>
#include <chrono>
#include <atomic>
#include <numeric>
#include <mutex>
#include <cstring> 
#include <iostream>
#include <errno.h>
#include "device.h"

#include "device_test.pb.h"

DEFINE_string(server_address, "", "Server listen address, may be IPV4/IPV6/UDS.");
DEFINE_bool(use_rdma, true, "Use RDMA or not");

using device_test::TestRequest;
using device_test::TestReply;

namespace device_test{
class DeviceTestImpl : public DeviceTest 
{
public:
  DeviceTestImpl() {}
  ~DeviceTestImpl() {}

  void Test(google::protobuf::RpcController* cntl_base,
            const TestRequest* request,
            TestReply* reply,
            google::protobuf::Closure* done)
  {
    brpc::ClosureGuard done_guard(done);

    if (request->has_device_path()) { // 检查是否为 open device
      std::cout << "open device, path: " << request->device_path() << std::endl;
      device_fd_ = ::open(request->device_path().c_str(), O_RDWR | O_DIRECT);
      if (device_fd_ == -1) {
        std::cerr << "Error opening device. device path: " << request->device_path() << ", error code: " << strerror(errno) << std::endl;
        exit(1);
      }
      return ;
    }
    if (device_fd_ == -1) {
      std::cerr << "设备尚未初始化" << std::endl;
      return ;
    }
    off_t offset = request->offset();
    const char* data = request->attachment().c_str();
    size_t data_size = request->attachment().size();

    void* aligned_buf = nullptr;
    int ret = posix_memalign(&aligned_buf, alignment_size_, data_size);
    if (ret != 0) {
        std::cerr << "Error allocating aligned memory: " << strerror(ret) << std::endl;
    }
    memcpy(aligned_buf, data, data_size);

    auto start_time = std::chrono::steady_clock::now();
    ssize_t bytes_written = pwrite(this->device_fd_, aligned_buf, data_size, offset);
    if (bytes_written == -1) {
      std::cerr << "RPC Server pwrite 失败: " << strerror(errno) << std::endl;
    }
    auto end_time = std::chrono::steady_clock::now();
    int64_t pwrite_latency_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();
    reply->set_pwrite_latency_ns(pwrite_latency_ns);

    free(aligned_buf);
  }

private:
  int device_fd_ = -1; // File descriptor for the NVMe device
  size_t alignment_size_ = 4096; // Device Block Size
};

}

int parse_point(const std::string &addr, butil::EndPoint &point){
  if (butil::str2endpoint(addr.c_str(), &point) < 0) {
    std::cerr << "Invalid listen address:" << addr;
    return -1;
  } 
  return 0;
}

void RunServer() 
{
  brpc::Server server;
  device_test::DeviceTestImpl test_service;
  if(server.AddService(&test_service, brpc::SERVER_DOESNT_OWN_SERVICE) != 0)
  {
    std::cerr<<"Fail to add service"<<std::endl;
    exit(-1);
  }
  std::string server_addr = FLAGS_server_address;
  brpc::ServerOptions options;
  options.socket_mode = FLAGS_use_rdma ? brpc::SOCKET_MODE_RDMA : brpc::SOCKET_MODE_TCP;
  butil::EndPoint point;
  parse_point(server_addr, point);

  if (server.Start(point, &options) != 0) {
    std::cerr << "FATAL: " << __func__ << " Fail to start rpc server " << std::endl;
    exit(-1);
  }
  std::cout << "Server listening on " << server_addr << std::endl;
  server.RunUntilAskedToQuit();
}

int main(int argc, char* argv[]) 
{
  if (argc != 3)
  {
    std::cerr << "argc: " << argc << std::endl;
    std::cerr << "Usage: " << argv[0] 
              << " --server_address=10.10.1.4:8001 "
              << " --use_rdma=true \n";
    return 0;
  }
  google::ParseCommandLineFlags(&argc, &argv, true);

  int rc = ibv_fork_init();
  if (rc)
  {
    std::cerr<<"ibv_for_init failed\n";
    exit(-1);
  }

  RunServer();

  return 0;
}
