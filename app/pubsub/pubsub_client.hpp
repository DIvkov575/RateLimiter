#pragma once
// - topic
// - order_by key

// for node in num nodes
// create qeueu per topic per node
// consistent hash order_by key to node
// register client consumerproducer (topic)
  // send request to node based on consistent hash order-by key

// our version
// for node in num nodes
// consistent hash order_by key to node
// register client consumerproducer
//
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <string_view>
#include <ranges>
#include <functional>


#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../../lib.hpp"
// #include "../../lib/services/services.hpp"
#include "pubsub_config.hpp"


// class PubsubWorker: public BaseService<PubsubConfig<>> {
//   public:
//   PubsubWorker():
//     BaseService<PubsubConfig<>>(PubsubConfig(Config::from_file("config.json")))
//   {}
// };
//
//
// class Pubsub {
//   PubsubConfig<> config;
//   public:
//   Pubsub() { }
// };
//



template<
std::derived_from<Clock> ClockT = SystemClock,
std::derived_from<Config> ConfigT = Config
>
class Client {
  public:
  ConfigT config;

  Client(): config(Config::from_file("config.json")) {}
  Client(ConfigT _cfg): config(_cfg) {}


  Endpoint shard_to_endpoint(std::string key) {
    if (this->config.kte.size() == 0) { throw std::runtime_error("config missing worker endpoints");}

    auto it = this->config.kte.find(key);
    if (it == this->config.kte.end()) {
      return this->config.kte.begin()->second;
    } else {
      return it->second;
    }
  }


  static inline Fd connect_to_endpoint(const Endpoint& ep) {
    return connect_to_endpoint(ep.host, ep.port);
  }
  static inline Fd connect_to_endpoint(const std::string& host, uint16_t port) {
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

  template<typename... Headers>
  Response send(
     const Endpoint& ep,
     const std::string& uri,
     const std::string& body,
     Headers&&... headers) {

    std::string req = RequestFactory()
      .set_method(method::POST{})
      .set_uri(uri)
      .set_header("Host", ep.host)
      .set_headers(std::forward<Headers>(headers)...)
      .set_body(body)
      .force_build()
      .to_string();

    std::string_view data(req);

    Fd fd = Client<>::connect_to_endpoint(ep);

    while (!data.empty()) {
      ssize_t n = write(fd.get(), data.data(), data.size());
      if (n < 0) {
        if (errno == EINTR) continue;
        throw std::runtime_error("write failed");
      }
      data.remove_prefix(n);
    }

    // todo:
    // - wait and recieve and parse response
    return Response::status200();
  }

};


template<
  std::derived_from<Clock> ClockT = SystemClock,
  std::derived_from<Logger> LoggerT = STFileLogger,
  typename T = std::string,
  std::derived_from<Config> ConfigT = PubsubConfig
>
class ProducerClient: 
  public Client<ClockT, ConfigT>
{
  public:
  ProducerClient(ConfigT _cfg): Client<ClockT, ConfigT>(_cfg) {}

  void publish(const std::string& message) { publish(message, std::string{}); }
  void publish(const std::string& message, const std::string& order_key) {

    Endpoint ep = this->shard_to_endpoint(order_key);
    Response res = this->send(
        ep,
        "pubsub/publish/",
        message,
        std::pair{"Order_key", order_key}
    );
    auto&& logger = LoggerT::create();
    logger.log("{}", res);
    
  }
};


// template<
//   std::derived_from<Clock> ClockT = SystemClock,
//   typename Orderby_key_T = std::string,
//   typename T = std::string
// >
// class Consumer: 
//   public Client<ClockT, PubsubConfig<Orderby_key_T>> 
// {
//   public:
//   Consumer() = default;
//   void consume(const std::string& message, const Orderby_key_T& order_key) {
//     Endpoint ep = this->config.kte[order_key];
//     Reponse res = send(
//         ep,
//         "pubsub/consume/"
//         ""
//     );
//   }
// };
//
