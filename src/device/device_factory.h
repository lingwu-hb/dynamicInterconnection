#pragma once

#include "device.h"
#include "config/device_config.h"
#include <vector>

class DeviceFactory {
public:
  static std::vector<Device*> CreateDevice(DeviceConfig &device_config);
};