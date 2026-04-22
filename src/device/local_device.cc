#include "local_device.h"
#include <cstring>  // 添加这个头文件用于 memset
#include <iostream> // 添加这个头文件用于 std::cerr
#include <errno.h>  // 添加这个头文件用于 errno

LocalDevice::LocalDevice(const SingleDeviceConfig& config) : Device(config) {}

bool LocalDevice::open() 
{
  fd = ::open(device_config.path.c_str(), O_RDWR | O_DIRECT);
  if (fd == -1) {
    std::cerr << "打开设备 " << device_config.path << " 失败: " << strerror(errno) << std::endl;
    return false;
  }
  return true;
}

void LocalDevice::close()
{
  if (fd != -1) {
    ::close(fd);
    fd = -1;
  }
}

bool LocalDevice::do_io(Object* object)
{
  off_t offset = cur_lba.fetch_add(object->size);
  if (offset > device_config.size) {
    offset = 0;
    cur_lba = 0;
  }
  posix_memalign(&object->buffer, 4096, object->size);
  memset(object->buffer, 0xAA, object->size);
  ssize_t ret = pwrite(fd, object->buffer, object->size, offset);
  free(object->buffer);
  if (ret == static_cast<ssize_t>(object->size)) {
    num_cnt ++;
    bytes_cnt += object->size;
    return true;
  }
  
  return false;
}
// const void* buffer, size_t size, off_t offset) 