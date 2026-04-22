#pragma once
#include <cstdint>
#define ISAL_ARCH_X86_64 1
#define ISAL_CRYPTO_DISABLE 0
struct isal_qp { int _unused; };
static inline void isa_l_crc32_ui32(uint32_t* crc, uint32_t input, uint32_t init_crc) { (void)crc; (void)input; (void)init_crc; }
