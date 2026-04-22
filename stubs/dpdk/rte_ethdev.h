#pragma once
#include <cstdint>
struct rte_eth_conf { int _unused; };
struct rte_eth_dev_info { int _unused; };
struct rte_eth_stats { uint64_t ipackets, opackets, ibytes, obytes, imissed, ierrors, oerrors, rx_nombuf; };
static inline int rte_eth_dev_info_get(uint16_t port_id, struct rte_eth_dev_info* dev_info) { (void)port_id; (void)dev_info; return 0; }
static inline int rte_eth_stats_get(uint16_t port_id, struct rte_eth_stats* stats) { (void)port_id; (void)stats; return 0; }
static inline uint16_t rte_eth_rx_burst(uint16_t port_id, uint16_t queue_id, void** rx_pkts, uint16_t nb_pkts) { (void)port_id; (void)queue_id; (void)rx_pkts; (void)nb_pkts; return 0; }
static inline uint16_t rte_eth_tx_burst(uint16_t port_id, uint16_t queue_id, void** tx_pkts, uint16_t nb_pkts) { (void)port_id; (void)queue_id; (void)tx_pkts; (void)nb_pkts; return 0; }
