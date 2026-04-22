#pragma once
#include <cstdint>
struct rte_bus { int _unused; };
struct rte_device { int _unused; };
static inline void rte_bus_register(struct rte_bus* bus) { (void)bus; }
static inline void rte_bus_unregister(struct rte_bus* bus) { (void)bus; }
