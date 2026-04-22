#pragma once
#include <cstdint>
struct rte_timer { int _unused; };
struct rte_timer_ops { int _unused; };
struct rte_timer_data { int _unused; };
typedef uint64_t rte_timer_t;
typedef void (*rte_timer_cb_t)(struct rte_timer*, void*);
static inline void rte_timer_init(struct rte_timer* ti) { (void)ti; }
static inline int rte_timer_reset(struct rte_timer* ti, uint64_t ticks, unsigned timetype, unsigned cpu_id, rte_timer_cb_t f, void* arg) { (void)ti; (void)ticks; (void)timetype; (void)cpu_id; (void)f; (void)arg; return 0; }
static inline int rte_timer_stop(struct rte_timer* ti) { (void)ti; return 0; }
static inline void rte_timer_manage(void) {}
