#pragma once
#include <cstdint>
struct spdk_notify { int _unused; };
static inline void spdk_notify_send(const char* type, const char* msg) { (void)type; (void)msg; }
static inline void spdk_notify_init(void) {}
