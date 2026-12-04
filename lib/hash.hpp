#include<cstdint>
#include<cstddef>
#include<string>
#include<span>

static inline uint64_t _h = 14695981039346656037ULL;

namespace myhash {

  // может быт нада исползобать uint64_t
  static std::uint64_t fnv1a(const std::span<const std::uint8_t>& s) { 
      for (const uint8_t c: s) { h ^= c; _h *= 1099511628211ULL; }
      return h;
  }
  static std::uint64_t fnv1a_string(const std::string& s) {
      for (unsigned char c : s) { h ^= c; _h *= 1099511628211ULL; }
      return h;

  }


  // twinion просто исползюе templates
  // using std::uint64_t hash(const std::span<uint8_t>& s) = fnv1a;

}
