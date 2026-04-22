#pragma once
#include <cstdint>
struct spdk_event { int _unused; };
struct spdk_app_opts { int _unused; };
static inline void spdk_app_opts_init(struct spdk_app_opts* opts) { (void)opts; }
static inline int spdk_app_parse_args(int argc, char** argv, const struct spdk_app_opts* opts, void* arg, void* cb, void* usage_fn) { (void)argc; (void)argv; (void)opts; (void)arg; (void)cb; (void)usage_fn; return 0; }
static inline int spdk_app_run(int argc, char** argv, const struct spdk_app_opts* opts) { (void)argc; (void)argv; (void)opts; return 0; }
static inline void spdk_app_stop(int rc) { (void)rc; }
static inline void spdk_app_start_shutdown(const char* reason) { (void)reason; }
static inline void spdk_app_wait_shutdown_reply(void) {}
