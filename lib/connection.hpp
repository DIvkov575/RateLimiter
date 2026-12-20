#pragma once

#include <utility>

#include <unistd.h>

// Owns a file descriptor. Move-only, closes on destruction.
class Fd {
  int fd_ = -1;

  public:
  Fd() = default;
  explicit Fd(int fd) : fd_(fd) {}
  Fd(Fd&& o) noexcept : fd_(std::exchange(o.fd_, -1)) {}
  Fd& operator=(Fd&& o) noexcept {
    if (this != &o) {
      reset();
      fd_ = std::exchange(o.fd_, -1);
    }
    return *this;
  }
  Fd(const Fd&) = delete;
  Fd& operator=(const Fd&) = delete;
  ~Fd() { reset(); }

  void reset() {
    if (fd_ >= 0) ::close(fd_);
    fd_ = -1;
  }
  int get() const { return fd_; }

  bool invalid() const {
    return fd_ < 0;
  }
};

// A client socket plus the request read from it.
// Travels through the request queue, so whoever consumes it can reply on fd.
template<typename T>
struct Connection {
  Fd fd;
  T req;
};
