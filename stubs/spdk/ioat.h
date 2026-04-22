#pragma once
#include <cstdint>
struct spdk_ftl { int _unused; };
struct spdk_ioat { int _unused; };
static inline int spdk_bdev_ioat_create(struct spdk_bdev* bdev, uint16_t channel_id) { (void)bdev; (void)channel_id; return 0; }
static inline void spdk_ioat_set_location(struct spdk_ioat* ioat, uint64_t src, uint64_t dst, size_t size) { (void)ioat; (void)src; (void)dst; (void)size; }
