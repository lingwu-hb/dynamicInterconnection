#pragma once
#include <cstdint>
struct isal_crypto_perf_stats { uint64_t encrypt_ops, decrypt_ops; };
struct isal_crypto_op { int _unused; };
struct isal_crypto_job { int _unused; };
static inline struct isal_crypto_job* isal_crypto_job_info_init(void) { return nullptr; }
static inline struct isal_crypto_job* isal_submit_crypto_job(struct isal_crypto_job* job) { (void)job; return nullptr; }
static inline void isal_crypto_process_job(struct isal_crypto_job* job) { (void)job; }
