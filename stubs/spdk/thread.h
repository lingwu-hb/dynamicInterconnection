#pragma once
#include <cstdint>
struct spdk_thread { int _unused; };
static inline struct spdk_thread* spdk_thread_create(const char* name, void* opts) { (void)name; (void)opts; return nullptr; }
static inline void spdk_thread_exit(struct spdk_thread* thread) { (void)thread; }
static inline struct spdk_thread* spdk_thread_get_current(void) { return nullptr; }
static inline bool spdk_thread_is_exited(struct spdk_thread* thread) { (void)thread; return true; }
