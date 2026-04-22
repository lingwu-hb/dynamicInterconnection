#pragma once
#include <cstdint>
struct spdk_rdma { int _unused; };
static inline int spdk_rdma_check_proto_error(void) { return 0; }
static inline void spdk_rdma_set_credits(struct spdk_rdma_conn* conn, uint32_t credits) { (void)conn; (void)credits; }
