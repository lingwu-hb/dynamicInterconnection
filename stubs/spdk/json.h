#pragma once
#include <cstdint>
struct spdk_json_val { int _unused; };
struct spdk_json_parse_ctx { int _unused; };
static inline int spdk_json_decode(const struct spdk_json_val* vals, size_t max_cnt, void* obj, const struct spdk_json_decode_opts* opts) { (void)vals; (void)max_cnt; (void)obj; (void)opts; return 0; }
static inline struct spdk_json_val* spdk_json_parse(const char* str, size_t len, size_t max_cnt, void* obj, size_t obj_size, const struct spdk_json_decode_opts* opts) { (void)str; (void)len; (void)max_cnt; (void)obj; (void)obj_size; (void)opts; return nullptr; }
