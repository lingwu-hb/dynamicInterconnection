#pragma once
#include <cstdint>
struct spdk_jsonrpc_request { int _unused; };
static inline void spdk_jsonrpc_write_result(struct spdk_jsonrpc_request* req, const char* result) { (void)req; (void)result; }
static inline void spdk_jsonrpc_send_error(struct spdk_jsonrpc_request* req, int error_code, const char* msg) { (void)req; (void)error_code; (void)msg; }
