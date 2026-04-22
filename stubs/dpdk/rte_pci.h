#pragma once
#include <cstdint>
struct rte_pci_addr { int _unused; };
struct rte_pci_device { int _unused; };
struct rte_pci_driver { int _unused; };
static inline void rte_pci_device_name(const struct rte_pci_addr* addr, char* name, size_t n) { (void)addr; (void)name; (void)n; }
static inline void rte_pci_dump(FILE* f, struct rte_pci_device* dev) { (void)f; (void)dev; }
