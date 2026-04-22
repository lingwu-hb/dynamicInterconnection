#pragma once
#include <cstdint>
#define SPDK_TRACE_INVALID       0
#define SPDK_MAX_TRACE_ARG       5
struct spdk_trace { int _unused; };
struct spdk_trace_entry { uint64_t tsc; uint32_t object; uint16_t type; uint8_t num_args; uint64_t args[SPDK_MAX_TRACE_ARG]; };
static inline void spdk_trace_init(uint64_t max_trace_entries) { (void)max_trace_entries; }
static inline void spdk_trace_add_thread(struct spdk_trace* trace, uint32_t thread_id, void* thread_ctx) { (void)trace; (void)thread_id; (void)thread_ctx; }
static inline void spdk_trace_record(uint8_t type, uint16_t object, uint32_t size, uint8_t num_args, uint64_t* args) { (void)type; (void)object; (void)size; (void)num_args; (void)args; }
