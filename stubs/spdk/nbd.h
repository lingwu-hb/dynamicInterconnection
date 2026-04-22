#pragma once
#include <cstdint>
struct spdk_nbd { int _unused; };
static inline int spdk_nbd_start(const char* nbd_path, struct spdk_bdev* bdev) { (void)nbd_path; (void)bdev; return 0; }
static inline void spdk_nbd_stop(struct spdk_nbd* nbd) { (void)nbd; }
