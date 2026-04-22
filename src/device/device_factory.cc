#include "device_factory.h"
#include "device.h"
#include "local_device.h"
#include "nof_device.h"
#include "rpc_device.h"

std::vector<Device*> DeviceFactory::CreateDevice(DeviceConfig &device_config)
{
  std::vector<Device*> devices;
  for(auto single_device_config : device_config.devices) {
    Device* device;
    if(single_device_config.type == "local") {
      device = new LocalDevice(single_device_config);
    } 
    else if(single_device_config.type == "nof") {
      device = new NoFDevice(single_device_config);
    } 
    else if(single_device_config.type == "rpc") {
      device = new RPCDevice(single_device_config);
    } 
    else {
      std::cerr << "invalid device type: " << single_device_config.type << std::endl;
      exit(1);
    }
    devices.push_back(device);
  }
  return devices;
}