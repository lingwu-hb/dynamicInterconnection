#pragma once
#include <cstdint>
static inline void spdk_conf_set_as_default(void) {}
static inline struct spdk_conf* spdk_conf_allocate(void) { return nullptr; }
static inline void spdk_conf_free(struct spdk_conf* conf) { (void)conf; }
static inline void spdk_conf_read_fp(struct spdk_conf* conf, FILE* fp) { (void)conf; (void)fp; }
