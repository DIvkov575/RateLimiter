#pragma once

#include<expected>
#include<stdexcept>

template <typename T, typename E>
T unwrap(std::expected<T, E>&& r) {
  if (!r) throw std::runtime_error(r.error());
  if constexpr (!std::is_void_v<T>) return std::move(*r);
}
