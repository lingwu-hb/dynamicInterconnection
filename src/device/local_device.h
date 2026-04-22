#pragma once

#include "device.h"

class LocalDevice: public Device {
public:
  LocalDevice(const SingleDeviceConfig& config);

  bool open() override;
  void close() override;
  bool do_io(Object* object) override;

private:
  int fd;
  std::atomic<uint64_t> cur_lba{0};
};
  