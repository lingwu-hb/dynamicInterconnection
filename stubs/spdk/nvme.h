#pragma once

#include <cstdint>
#include <cstdbool>
#include <cstddef>

#define SPDK_VERSION 0
#define SPDK_VERSION_MAJOR 0
#define SPDK_VERSION_MINOR 0

struct spdk_nvme_transport_id {
    char trtype[32];
    char adrfam[32];
    char traddr[256];
    char trsvcid[32];
    char subnqn[256];
    char hostnqn[256];
    char hostaddr[256];
};

struct spdk_nvme_ctrlr_opts {
    uint32_t opts_size;
    bool fabrics_connect_timeout_us;
    uint32_t nr_poll_groups;
    bool use_cuda_peer2peer;
    bool keep_alive_timeout_ms;
    uint32_t admin_timeout_ms;
    uint32_t io_timeout_ms;
    uint32_t fabrics_retry_count;
    int32_t io_queue_size;
    int32_t io_queue_requests;
};

struct spdk_nvme_ctrlr { int _unused; };
struct spdk_nvme_ns { int _unused; };
struct spdk_nvme_qpair { int _unused; };
struct spdk_nvme_poll_group { int _unused; };
struct spdk_nvme_probe_ctx { int _unused; };
struct spdk_nvme_io_qpair_opts {
    uint32_t opts_size;
    bool create_only;
    bool async_mode;
    int32_t io_queue_size;
    int32_t io_queue_requests;
};

#define SPDK_NVME_IO_QPAIR_OPTS_INITIALIZER { 0, false, false, 0, 0 }

struct spdk_nvme_cpl {
    struct {
        uint16_t sc;
        uint16_t sct;
        uint8_t crc;
        uint16_t status;
    } status;
    uint32_t cdw0;
    uint64_t byte_count;
    uint16_t lpaddr_lo;
    uint16_t lpaddr_hi;
};

static inline int spdk_nvme_transport_id_parse(
    struct spdk_nvme_transport_id* trid, const char* str) { (void)trid; (void)str; return 0; }

static inline struct spdk_nvme_ns* spdk_nvme_ctrlr_get_ns(
    struct spdk_nvme_ctrlr* ctrlr, uint32_t nsid) { (void)ctrlr; (void)nsid; return nullptr; }

static inline uint64_t spdk_nvme_ns_get_size(struct spdk_nvme_ns* ns) { (void)ns; return 0; }
static inline uint64_t spdk_nvme_ns_get_num_sectors(struct spdk_nvme_ns* ns) { (void)ns; return 0; }
static inline uint32_t spdk_nvme_ns_get_sector_size(struct spdk_nvme_ns* ns) { (void)ns; return 512; }
static inline bool spdk_nvme_ns_is_active(struct spdk_nvme_ns* ns) { (void)ns; return true; }
static inline struct spdk_nvme_ctrlr* spdk_nvme_ns_get_ctrlr(struct spdk_nvme_ns* ns) { (void)ns; return nullptr; }
static inline uint32_t spdk_nvme_ctrlr_get_max_xfer_size(struct spdk_nvme_ctrlr* ctrlr) { (void)ctrlr; return 131072; }
static inline bool spdk_nvme_ctrlr_is_failed(struct spdk_nvme_ctrlr* ctrlr) { (void)ctrlr; return false; }
static inline void spdk_nvme_ctrlr_get_default_io_qpair_opts(
    struct spdk_nvme_ctrlr* ctrlr,
    struct spdk_nvme_io_qpair_opts* opts,
    size_t opts_size) { (void)ctrlr; (void)opts; (void)opts_size; }

static inline struct spdk_nvme_qpair* spdk_nvme_ctrlr_alloc_io_qpair(
    struct spdk_nvme_ctrlr* ctrlr,
    const struct spdk_nvme_io_qpair_opts* opts,
    size_t opts_size) { (void)ctrlr; (void)opts; (void)opts_size; return nullptr; }

static inline int spdk_nvme_ctrlr_free_io_qpair(struct spdk_nvme_qpair* qpair) { (void)qpair; return 0; }
static inline int spdk_nvme_ctrlr_connect_io_qpair(struct spdk_nvme_ctrlr* ctrlr, struct spdk_nvme_qpair* qpair) { (void)ctrlr; (void)qpair; return 0; }
static inline int spdk_nvme_ctrlr_process_admin_completions(struct spdk_nvme_ctrlr* ctrlr) { (void)ctrlr; return 0; }

static inline int spdk_nvme_poll_group_add(struct spdk_nvme_poll_group* group, struct spdk_nvme_qpair* qpair) { (void)group; (void)qpair; return 0; }
static inline int64_t spdk_nvme_poll_group_process_completions(
    struct spdk_nvme_poll_group* group,
    uint32_t max_events,
    void (*disconnected_cb)(struct spdk_nvme_qpair*, void*) = nullptr) { (void)group; (void)max_events; (void)disconnected_cb; return 0; }

static inline void spdk_nvme_detach(struct spdk_nvme_ctrlr* ctrlr) { (void)ctrlr; }

typedef bool (*spdk_nvme_probe_cb_fn)(void* arg, const struct spdk_nvme_transport_id* trid, struct spdk_nvme_ctrlr_opts* opts);
typedef void (*spdk_nvme_attach_cb_fn)(void* arg, const struct spdk_nvme_transport_id* trid, struct spdk_nvme_ctrlr* ctrlr, const struct spdk_nvme_ctrlr_opts* opts);
typedef void (*spdk_nvme_cmd_cb_fn)(void* arg, const struct spdk_nvme_cpl* cpl);

static inline int spdk_nvme_probe(
    const struct spdk_nvme_transport_id* trid,
    void* arg,
    spdk_nvme_probe_cb_fn probe_cb,
    spdk_nvme_attach_cb_fn attach_cb,
    void* cb_ctx) { (void)trid; (void)arg; (void)probe_cb; (void)attach_cb; (void)cb_ctx; return 0; }

static inline struct spdk_nvme_poll_group* spdk_nvme_poll_group_create(
    void* ctx, const struct spdk_nvme_ctrlr_opts* opts) { (void)ctx; (void)opts; return nullptr; }

static inline int spdk_nvme_ns_cmd_write(
    struct spdk_nvme_ns* ns,
    struct spdk_nvme_qpair* qpair,
    void* buf,
    uint64_t lba,
    uint32_t lba_count,
    spdk_nvme_cmd_cb_fn cb_fn,
    void* cb_arg,
    uint32_t io_flags) {
    (void)ns; (void)qpair; (void)buf; (void)lba; (void)lba_count; (void)cb_fn; (void)cb_arg; (void)io_flags;
    return 0;
}

static inline bool spdk_nvme_cpl_is_error(const struct spdk_nvme_cpl* cpl) { (void)cpl; return false; }
static inline int spdk_nvme_qpair_get_failure_reason(struct spdk_nvme_qpair* qpair) { (void)qpair; return 0; }
