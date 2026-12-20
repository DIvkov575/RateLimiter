#pragma once

#include <cerrno>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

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

template<typename T>
struct Connection {
  Fd fd;
  T req;
};

inline Fd connect_to(const std::string& host, uint16_t port) {
  addrinfo hints{}, *res;
  hints.ai_family   = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  int rc = getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &res);
  if (rc != 0) throw std::runtime_error(std::string("getaddrinfo: ") + gai_strerror(rc));

  Fd fd;
  for (addrinfo* p = res; p; p = p->ai_next) {
    Fd s(socket(p->ai_family, p->ai_socktype, p->ai_protocol));
    if (s.invalid()) continue;
    if (connect(s.get(), p->ai_addr, p->ai_addrlen) == 0) { fd = std::move(s); break; }
  }
  freeaddrinfo(res);
  if (fd.invalid()) throw std::runtime_error("cannot connect to " + host + ":" + std::to_string(port));
  return fd;
}

inline void send_all(const Fd& fd, std::string_view data) {
  while (!data.empty()) {
    ssize_t n = write(fd.get(), data.data(), data.size());
    if (n < 0) {
      if (errno == EINTR) continue;
      throw std::runtime_error("write failed");
    }
    data.remove_prefix(n);
  }
}
