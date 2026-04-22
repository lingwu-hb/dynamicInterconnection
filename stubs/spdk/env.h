#pragma once

#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <cstring>

struct spdk_env_opts {
    uint32_t opts_size;
    const char* shm_id;
    const char* hugemem_dir;
    const char* hugesize_str;
    uint64_t hugemem_size;
    uint32_t main_lcore;
    uint32_t mem_size;
    bool no_pci;
    bool hugeperm;
    bool unprivileged_hugepage;
    bool num_pci_addr;
    bool num_entries;
    bool max_login_attempts;
    bool master_core;
    int  corelist[64];
    int  coremask[8];
    int  log_level;
    int  TdFileNum;
    bool delay_threads;
};

struct spdk_conf { int _unused; };

static inline void spdk_env_opts_init(struct spdk_env_opts* opts) { (void)opts; }
static inline int spdk_env_init(const struct spdk_env_opts* opts) { (void)opts; return 0; }
static inline void spdk_env_fini(void) {}
static inline void spdk_unaffinitize_thread(void) {}
static inline void* spdk_dma_malloc(size_t size, size_t align, size_t* phys_addr) {
    (void)align; (void)phys_addr;
    void* p = nullptr; posix_memalign(&p, 4096, size); return p; }
static inline void* spdk_dma_zmalloc(size_t size, size_t align, size_t* phys_addr) {
    void* p = spdk_dma_malloc(size, align, phys_addr);
    if (p) memset(p, 0, size);
    return p; }
static inline void spdk_dma_free(void* buf) { free(buf); }
