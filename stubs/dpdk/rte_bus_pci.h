#pragma once
#include <cstdint>
#define SPDK_KVA 0
#define SPDK_LBA 0
#define SPDK_VTOPHYSADDR(x) 0
#define SPDK_IS_DIGIT(c) ((c) >= '0' && (c) <= '9')
#define SPDK_PCI_MAX_DEVICES 32
#define SPDK_PCI_MAX_CLASS 16
#define SPDK_PCI_MAX_BUS 256
#define SPDK_PCI_MAX_DOMAIN 65535
#define SPDK_PCI_MAX_FUNC 8
#define SPDK_PCI_SLOT(devfn) (((devfn) >> 3) & 0x1f)
#define SPDK_PCI_FUNC(devfn) ((devfn) & 0x07)
#define SPDK_PCI_DEVFN(slot, func) ((((slot) & 0x1f) << 3) | ((func) & 0x07))
struct spdk_pci_device { int _unused; };
struct spdk_pci_addr { int _unused; };
struct spdk_pci_id { uint16_t vendor_id, device_id, subsystem_vendor_id, subsystem_device_id; };
static inline int spdk_pci_addr_compare(const struct spdk_pci_addr* a1, const struct spdk_pci_addr* a2) { (void)a1; (void)a2; return 0; }
