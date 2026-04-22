#pragma once

#include <cstdint>
#include <cstdarg>
#include <stdio.h>
#include <stdlib.h>

#define RTE_LOG_LEVEL 4
#define RTE_LOG_EMERG 0
#define RTE_LOG_ALERT 1
#define RTE_LOG_CRIT 2
#define RTE_LOG_ERR 3
#define RTE_LOG_WARNING 4
#define RTE_LOG_NOTICE 5
#define RTE_LOG_INFO 6
#define RTE_LOG_DEBUG 7
#define RTE_LOGTYPE_EAL 0
#define RTE_LOGTYPE_MALLOC 1
#define RTE_LOGTYPE_RING 2
#define RTE_LOGTYPE_MEMPOOL 3
#define RTE_LOGTYPE_TIMER 4
#define RTE_LOG_REGISTER(logtype, name) extern int dummy_##logtype
static inline void rte_panic(const char* format, ...) { (void)format; while(1); }
static inline void rte_exit(int exit_code, const char* format, ...) { (void)format; exit(exit_code); }
static inline void rte_log(uint32_t level, uint32_t logtype, const char* format, ...) { (void)level; (void)logtype; (void)format; }
