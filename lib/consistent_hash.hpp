#pragma once
#include <concepts>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <map>
#include <expected>
#include <format>
#include <unordered_map>
#include <map>

#include "hash.hpp"

template<typename NodeT, typename KeyT>
class HashRing {
  public:

  virtual std::expected<void, std::string> add(NodeT) = 0;
  virtual void remove(NodeT) = 0;
  virtual NodeT get(KeyT) = 0;
};

template<typename NodeT, typename KeyT = std::string, size_t VNodes = 75>
class MapHashRing: public HashRing<NodeT, KeyT> {
  std::map<uint64_t, NodeT> ring;
  std::unordered_map<NodeT, std::vector<uint64_t>> node_hashes;


  uint64_t hash_key(KeyT key) {
    if constexpr (std::convertible_to<KeyT, std::string>) {
      return myhash::fnv1a_string(key);
    } else {
      std::array<std::uint8_t, sizeof(KeyT)> storage;
      std::memcpy(storage.data(), &key, sizeof key);
      return myhash::fnv1a(storage);
    }
  }

  uint64_t hash_vnode(NodeT node, size_t salt) {
    std::array<std::uint8_t, sizeof(NodeT) + sizeof(size_t)> storage;
    std::span<std::uint8_t> buf{storage};

    std::memcpy(buf.data(), &node, sizeof node);
    std::memcpy(buf.last(sizeof salt).data(), &salt, sizeof salt);

    return myhash::fnv1a(buf);
  }

  public:
  MapHashRing() { }

  std::expected<void, std::string> add(NodeT node) {
    size_t placed = 0;
    size_t attempt = 0;

    for (; attempt < 200; ++attempt) {
      if (placed >= VNodes) { return {}; }; 
      uint64_t vnode_hash = hash_vnode(node, attempt);

      auto it = ring.find(vnode_hash);
      if (it == ring.end()) { // no found
          ring.insert({vnode_hash, node});
          node_hashes[node].push_back(vnode_hash);
          ++placed;
      } 
    }
    return std::unexpected(std::format("ran out of {} attempts", VNodes));
  }


  void remove(NodeT node) {
    for (uint64_t vnode_hash: node_hashes[node]) {
      ring.erase(vnode_hash);
    }
    node_hashes.erase(node);
  }

  NodeT get(KeyT key) {
      uint64_t key_hash = hash_key(key);
      auto it = ring.lower_bound(key_hash);
      return (it == ring.end())? ring.begin()->second: it->second;
  }
};
