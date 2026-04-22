#pragma once
#include <cstdint>
struct rte_ring { int _unused; };
static inline struct rte_ring* rte_ring_create(const char* name, unsigned count, int socket_id, unsigned flags) { (void)name; (void)count; (void)socket_id; (void)flags; return nullptr; }
static inline unsigned rte_ring_sc_dequeue_burst(struct rte_ring* r, void** obj_table, unsigned n) { (void)r; (void)obj_table; (void)n; return 0; }
static inline unsigned rte_ring_sp_enqueue_burst(struct rte_ring* r, void* const* obj_table, unsigned n) { (void)r; (void)obj_table; (void)n; return 0; }
static inline unsigned rte_ring_mc_dequeue_burst(struct rte_ring* r, void** obj_table, unsigned n) { (void)r; (void)obj_table; (void)n; return 0; }
static inline unsigned rte_ring_mp_enqueue_burst(struct rte_ring* r, void* const* obj_table, unsigned n) { (void)r; (void)obj_table; (void)n; return 0; }
#define RTE_RING_F_SC_DEQ 0
#define RTE_RING_F_MC 1
#define RTE_RING_F_MP 2
#define RTE_RING_F_SP 4
