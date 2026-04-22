#pragma once
#include <cstdint>
struct spdk_bdev { int _unused; };
struct spdk_bdev_desc { int _unused; };
struct spdk_io_channel { int _unused; };
struct spdk_bdev_io { int _unused; };
static inline struct spdk_bdev* spdk_bdev_claim(const char* name, struct spdk_bdev_desc* desc) { (void)name; (void)desc; return nullptr; }
static inline int spdk_bdev_open(struct spdk_bdev* bdev, bool write, void* ctx, void (*cb)(struct spdk_bdev* bdev, int rc, void* ctx)) { (void)bdev; (void)write; (void)ctx; (void)cb; return 0; }
static inline struct spdk_io_channel* spdk_bdev_get_io_channel(struct spdk_bdev_desc* desc) { (void)desc; return nullptr; }
static inline void spdk_put_io_channel(struct spdk_io_channel* ch) { (void)ch; }
static inline void spdk_bdev_close(struct spdk_bdev_desc* desc) { (void)desc; }
static inline uint64_t spdk_bdev_get_block_size(struct spdk_bdev* bdev) { (void)bdev; return 512; }
static inline uint64_t spdk_bdev_get_num_blocks(struct spdk_bdev* bdev) { (void)bdev; return 0; }
static inline int spdk_bdev_read(struct spdk_bdev_desc* desc, struct spdk_io_channel* ch, void* buf, uint64_t offset, uint64_t nbytes, void (*cb)(struct spdk_bdev_io* io, int rc, void* ctx), void* ctx) { (void)desc; (void)ch; (void)buf; (void)offset; (void)nbytes; (void)cb; (void)ctx; return 0; }
static inline int spdk_bdev_write(struct spdk_bdev_desc* desc, struct spdk_io_channel* ch, void* buf, uint64_t offset, uint64_t nbytes, void (*cb)(struct spdk_bdev_io* io, int rc, void* ctx), void* ctx) { (void)desc; (void)ch; (void)buf; (void)offset; (void)nbytes; (void)cb; (void)ctx; return 0; }
