#include "../lib/consistent_hash.hpp"
#include<cassert>
#include<string>
#include<vector>
#include<iostream>




void check_map_hash_ring_single_node() {

  MapHashRing<int, std::string> ring;
  ring.add(1);
  for (int i = 0; i < 100; ++i) { assert(ring.get("key" + std::to_string(i)) == 1); }
}



void check_map_hash_ring_deterministic() {

  MapHashRing<int> ring;
  ring.add(1);
  ring.add(2);
  ring.add(3);

  for (int i = 0; i < 100; ++i) {
    std::string key = "key" + std::to_string(i);

// #ifdef DEBUG
//         std::cout 
//           << ring.get(key)
//           << " " 
//           << ring.get(key)
//           << std::endl;
// #endif

    assert(ring.get(key) == ring.get(key));
  }
}



void check_map_hash_ring_remove() {
  MapHashRing<int, std::string> ring;
  ring.add(1);
  ring.add(2);
  ring.add(3);
  ring.remove(2);
  for (int i = 0; i < 1000; ++i) { assert(ring.get("key" + std::to_string(i)) != 2); }
}



void check_map_hash_ring_minimal_movement() {
  MapHashRing<int, std::string> ring;
  ring.add(1);
  ring.add(2);
  ring.add(3);

  std::vector<int> before;
  for (int i = 0; i < 1000; ++i) { before.push_back(ring.get("key" + std::to_string(i))); }

  ring.add(4);

  for (int i = 0; i < 1000; ++i) {
    int after = ring.get("key" + std::to_string(i));
    assert(after == before[i] || after == 4);
  }
}



int main() {
  check_map_hash_ring_single_node();
  check_map_hash_ring_deterministic();
  check_map_hash_ring_remove();
  check_map_hash_ring_minimal_movement();
}
