#pragma once
#include <cstdint>
struct rte_kvargs { int _unused; };
static inline struct rte_kvargs* rte_kvargs_parse(const char* args, const char* const* valid_keys) { (void)args; (void)valid_keys; return nullptr; }
static inline void rte_kvargs_free(struct rte_kvargs* kvargs) { (void)kvargs; }
static inline int rte_kvargs_count(struct rte_kvargs* kvargs, const char* key) { (void)kvargs; (void)key; return 0; }
