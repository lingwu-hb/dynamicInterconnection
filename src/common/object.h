#pragma once

#include <cstdint>
#include <cstddef>
#include <string> 

enum class OpCode {
  Write = 0,
  Read,
};

class Object {
public:
  uint64_t oid;
  size_t   size     = 4096;
  OpCode   opcode   = OpCode::Write;
  uint32_t priority = 0;
  size_t current_total_bytes = 0;
  void* buffer;
  std::string device_name = "";
};