#pragma once

#include <unordered_map>
#include <iostream>
#include <optional>
#include <mutex>

struct HotspotNode {
  uint64_t key;
  uint64_t cnt;
  HotspotNode* node_prev;
  HotspotNode* node_next;
  HotspotNode(const uint64_t k) 
    : key(k), cnt(1),
      node_prev(nullptr), node_next(nullptr) {}
};

class LRUChecker {
public:
  LRUChecker(uint64_t cap) 
    : lru_cap(cap), lru_size(0)
  {
    // 初始化哨兵节点
    lru_head = new HotspotNode(0);
    lru_tail = new HotspotNode(0);
    lru_head->node_next = lru_tail;
    lru_tail->node_prev = lru_head;
  }
  // 析构函数，释放内存
  ~LRUChecker() {
    clearList(lru_head, lru_tail);
    delete lru_head;
    delete lru_tail;
  }
  // 插入或更新缓存值
  int put(const uint64_t key) {
    auto it = hash_table.find(key);
    if (it != hash_table.end()) { // Cache hit
      HotspotNode* node = it->second;
      node->cnt++;
      moveToHead(node);
    } else { // Cache miss
      // 创建新节点并插入
      HotspotNode* newNode = new HotspotNode(key);
      hash_table[key] = newNode;
      addToHead(newNode);
      if (lru_size > lru_cap) { // 缓存溢出
        HotspotNode* tail = lru_tail->node_prev;
        removeFromList(tail);
        hash_table.erase(tail->key);
        delete tail;
      }
    }
    return 0;
  }

  // 获取缓存值
  int get(const uint64_t key, uint64_t& cnt) {
    auto it = hash_table.find(key);
    if (it == hash_table.end()) {
      return -1; // not found
    }
    HotspotNode* node = it->second;
    cnt = node->cnt;
    return 0;
  }

private:

  // KV Cache Hash Table
  std::unordered_map<uint64_t, HotspotNode*> hash_table;

  HotspotNode* lru_head, *lru_tail;  
  size_t lru_cap;  
  size_t lru_size;

  // 从链表中移除节点
  void removeFromList(HotspotNode* node) {
    node->node_prev->node_next = node->node_next;
    node->node_next->node_prev = node->node_prev;
    --lru_size; // LRU
  }

  // 将节点移动到链表头部
  void moveToHead(HotspotNode* node) {
    removeFromList(node);
    addToHead(node);
  }

  // 将节点添加到链表头部
  void addToHead(HotspotNode* node) {
    node->node_next = lru_head->node_next;
    lru_head->node_next->node_prev = node;
    lru_head->node_next = node;
    node->node_prev = lru_head;
    ++lru_size;
  }

  // 清空链表并释放内存
  void clearList(HotspotNode* head, HotspotNode* tail) {
    while (head->node_next != tail) {
      HotspotNode* node = head->node_next;
      removeFromList(node);
      hash_table.erase(node->key);
      delete node;
    }
  }
};