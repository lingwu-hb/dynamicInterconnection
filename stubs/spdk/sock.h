#pragma once
#include <cstdint>
struct spdk_sock { int _unused; };
static inline struct spdk_sock* spdk_sock_listen(const char* ip, int port) { (void)ip; (void)port; return nullptr; }
static inline struct spdk_sock* spdk_sock_connect(const char* ip, int port) { (void)ip; (void)port; return nullptr; }
static inline void spdk_sock_close(struct spdk_sock* sock) { (void)sock; }
static inline int spdk_sock_write(struct spdk_sock* sock, const void* buf, size_t len) { (void)sock; (void)buf; (void)len; return 0; }
static inline int spdk_sock_read(struct spdk_sock* sock, void* buf, size_t len) { (void)sock; (void)buf; (void)len; return 0; }
