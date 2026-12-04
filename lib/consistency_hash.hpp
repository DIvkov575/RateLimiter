#include <concepts>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <map>

#include "hash.hpp"

template<typename NodeT, typename MsgT>
class HashRing {
  public:

  virtual void add(NodeT) = 0;
  virtual void remove(NodeT) = 0;
  virtual NodeT get(MsgT) = 0;
};

template<typename NodeT, typename MsgT = std::string, size_t vnodes = 75>
class MapHR: public HashRing<NodeT, MsgT> {
  std::map<uint64_t, NodeT> mp;

  public:
  MapHR() { }

  void add(NodeT node) {
    size_t ctr = 0;
    size_t sizeofctr = sizeof(decltype(ctr));
    std::span<const std::uint8_t> rnode{reinterpret_cast<std::uint8_t*>(node), sizeof(node) +sizeofctr};

    while (ctr < 75) {
      std::memcpy(rnode.end() - sizeofctr, &ctr, sizeofctr);

      uint64_t hsh = myhash::fnv1a(rnode );
      auto it = mp.find(hsh);
      if (it != mp.end()) {
        
      }

    }

  }
  void remove(NodeT) = 0;
  NodeT get(MsgT) = 0;
};


