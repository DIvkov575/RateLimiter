#pragma once

#include <atomic>
#include <cassert>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>
#include <concepts>

#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>


#include "../lib.hpp"

class Endpoint {
  public:
  std::string host;
  uint16_t port;

  Endpoint(std::string str) {
    size_t c = str.find(":");
    host = str.substr(0,c);
    port = stoi(str.substr(c+1));
  }

  std::string to_string() {
    return host + ":" + std::to_string(port);
  }

};


// add validation to ensure T is a superclass of Request
template<typename T, std::derived_from<myqueue::Queue<Connection<T>>> Qtype, typename Log = Logger>
requires std::derived_from<T, Request> && std::constructible_from<T, Request>
class Network {
  struct Pending {
    Fd fd;
    RequestFactory factory;
  };

  const Config cfg;
  std::unordered_map<int, Pending> conns;
  std::vector<pollfd> fds;
  Fd lds;
  Qtype& message_queue;
  Log logger;

  std::atomic<bool> polling_on{true};
  std::thread poll_thread;

  public:

  Network(const Config& _cfg, Qtype& _msg_queue):
    cfg(_cfg),
    message_queue(_msg_queue)
  {
    if (create_listener() != 0) throw std::runtime_error("cannot create listener");
  }

  ~Network() {
    polling_on = false;
    if (poll_thread.joinable()) poll_thread.join();
  }

  void start_polling_thread() {
    polling_on = false;
    if (poll_thread.joinable()) poll_thread.join();
    polling_on = true;

    poll_thread = std::thread([this]() {
      while (polling_on && poll_once() >= 0) {}
    });
  }


  int create_listener() {
    addrinfo hints{}, *res;
    hints.ai_family   = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags    = AI_PASSIVE;
    int rc = getaddrinfo(nullptr, std::to_string(cfg.port).c_str(), &hints, &res);
    if (rc != 0) {
      logger.log("getaddrinfo: {}", gai_strerror(rc));
      return 1;
    }

    lds = Fd(socket(res->ai_family, res->ai_socktype, res->ai_protocol));
    if (lds.get() < 0) {
      perror("socket");
      freeaddrinfo(res);
      return 1;
    }
    if (::bind(lds.get(), res->ai_addr, res->ai_addrlen) < 0) {
      perror("bind");
      freeaddrinfo(res);
      return 1;
    }
    freeaddrinfo(res);
    if (listen(lds.get(), 1) < 0) {
      perror("listen");
      return 1;
    }

    fds.push_back({lds.get(), POLLIN, 0});

    logger.log("listening on port {}", cfg.port);
    return 0;
  }

  int poll_once() {
    if (poll(fds.data(), fds.size(), 100) < 0) return -1;
    assert((fds[0].events & POLLIN) != 0);

    if (fds[0].revents & POLLIN) {
      int fd = accept(fds[0].fd, nullptr, nullptr);
      if (fd >= 0) {
        fds.push_back({fd, POLLIN, 0});
        conns.emplace(fd, Pending{Fd(fd), RequestFactory{}});
        logger.log("client {} connected ({} total)", fd, fds.size() - 1);
      }
    }

    for (size_t i = fds.size() - 1; i >= 1; --i) {
      int fd = fds[i].fd;
      if (!(fds[i].revents & (POLLIN | POLLHUP | POLLERR))) continue;

      Pending& c = conns.at(fd);
      char buf[1024];
      ssize_t n;
      bool bad = false;
      while ((n = recv(fd, buf, sizeof buf, MSG_DONTWAIT)) > 0) {
        if (c.factory.append(std::string(buf, n)) < 0) { bad = true; break; }
      }

      if (c.factory.complete()) {
        // The Fd moves into the queue item, so it stays open for the reply.
        // If publish fails the item is not consumed, and the temporary closes it.
        message_queue.publish(Connection<T>{std::move(c.fd), T(c.factory.build())});
        conns.erase(fd);
        fds.erase(fds.begin() + i);
      } else if (bad || n == 0) {   // malformed, or client closed early
        conns.erase(fd);
        fds.erase(fds.begin() + i);
      }
    }
    return 0;
  }
};
