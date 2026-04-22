#pragma once

#include <cstdint>
#include <cstring>

struct rte_mempool { int _unused; };

static inline struct rte_mempool* rte_pktmbuf_pool_create(
    const char* name, unsigned n, unsigned cache_size,
    uint16_t priv_size, uint16_t data_room_size, int socket_id) {
    (void)name; (void)n; (void)cache_size;
    (void)priv_size; (void)data_room_size; (void)socket_id;
    return nullptr;
}

static inline void* rte_pktmbuf_mtod(const void* m, const void*) { (void)m; return nullptr; }

struct rte_mbuf { int _unused; };
