#pragma once

#include "device.h"
#include <brpc/channel.h>


class RPCDevice : public Device {
public:
  RPCDevice(const SingleDeviceConfig& config);

  bool open() override;
  void close() override;
  bool do_io(Object* object) override;

private:
  brpc::Channel* channel;
  std::atomic<uint64_t> cur_lba{0};
};
