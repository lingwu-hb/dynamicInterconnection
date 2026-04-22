#pragma once
#include <cstdint>
struct spdk_accel { int _unused; };
struct spdk_accel_task { int _unused; };
static inline int spdk_accel_submit_crc32c(struct spdk_accel_task* task, struct spdk_accel_sequence* seq, void* dst, void* src, uint64_t nbytes, uint32_t prev_crc) { (void)task; (void)seq; (void)dst; (void)src; (void)nbytes; (void)prev_crc; return 0; }
static inline int spdk_accel_submit_copy(struct spdk_accel_task* task, struct spdk_accel_sequence* seq, void* dst, void* src, uint64_t nbytes) { (void)task; (void)seq; (void)dst; (void)src; (void)nbytes; return 0; }
