#include "rpc_device.h"
#include "device_test.pb.h"
#include <brpc/socket_mode.h>

using device_test::TestRequest;
using device_test::TestReply;


RPCDevice::RPCDevice(const SingleDeviceConfig& config) : 
  Device(config) {}

bool RPCDevice::open()
{
  // 创建 brpc Channel
  brpc::ChannelOptions options;
  options.socket_mode = device_config.use_rdma ? brpc::SOCKET_MODE_RDMA : brpc::SOCKET_MODE_TCP;
  options.protocol = "baidu_std";
  options.connection_type = "single";
  options.timeout_ms = 2000;
  options.max_retry = 0;
  channel = new brpc::Channel();
  if (channel->Init(device_config.addr.c_str(), &options) != 0) {
    std::cerr << "Fail to initialize channel" << std::endl;
    exit(-1);
  }
  
  // 发送 open device 命令
  TestRequest request;
  TestReply reply;
  request.set_device_path(device_config.path);
  brpc::Controller cntl;
  device_test::DeviceTest_Stub stub(this->channel);
  stub.Test(&cntl, &request, &reply, NULL);
  if (cntl.Failed()) {
    std::cerr << "brpc failed" << std::endl;
    return false;
  }
  return true;
}

void RPCDevice::close()
{
  // Do nothing
}

bool RPCDevice::do_io(Object* object)
{
  off_t offset = cur_lba.fetch_add(object->size);
  if (offset > device_config.size) {
    offset = 0;
    cur_lba = 0;
  }
  
  TestRequest request;
  TestReply reply;
  request.set_offset(offset);
  request.set_attachment(std::string(object->size, 'x'));
  brpc::Controller cntl;
  device_test::DeviceTest_Stub stub(this->channel);
  stub.Test(&cntl, &request, &reply, NULL);

  if (cntl.Failed()) {
    std::cerr << "brpc failed" << std::endl;
    return false;
  } 
  num_cnt ++;
  bytes_cnt += object->size;
  return true;
}