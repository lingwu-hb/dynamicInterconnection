#pragma once
#include <cstdint>
#define SPDK_ENV_SPDK_ASAN_ENABLED 0
#define SPDK_MAX_ZERO_COPY_SIZE 1048576
struct spdk_vtophys_translation_ctx { int _unused; };
static inline int spdk_vtophys(void* buf, uint64_t* phys_addr) { (void)buf; (void)phys_addr; return 0; }
static inline bool spdk_vtophys_is_4k_aligned(void* buf) { (void)buf; return true; }
