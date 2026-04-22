#pragma once

#include "vector"
#include "device/device.h"
#include "common/object.h"

class Classifier {
protected:
  std::vector<Device*> _devices;
public:
  Classifier(std::vector<Device*> devices) : _devices(devices) {}
  virtual Device* choose_device(Object *info) = 0;
};