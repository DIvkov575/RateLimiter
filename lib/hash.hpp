#pragma once
#include<cstdint>
#include<cstddef>
#include<string>
#include<span>

constexpr static inline uint64_t _h = 14695981039346656037ULL;


namespace myhash {

  // может быт нада исползобать uint64_t
  static inline std::uint64_t fnv1a(const std::span<const std::uint8_t>& s) { 
      uint64_t fnv_state = _h;
      for (const uint8_t c: s) { fnv_state ^= c; fnv_state *= 1099511628211ULL; }
      return fnv_state;
  }
  static inline std::uint64_t fnv1a_string(const std::string& s) {
      uint64_t fnv_state = _h;
      for (unsigned char c : s) { fnv_state ^= c; fnv_state *= 1099511628211ULL; }
      return fnv_state;

  }


  // twinion просто исползюе templates
  // using std::uint64_t hash(const std::span<uint8_t>& s) = fnv1a;

}
