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

#include "../lib.hpp"
#include "pubsub_config.hpp"

using RequestType = Request;


template<
  std::derived_from<Config> ConfigT = Config,
  std::derived_from<Clock> ClockT = SystemClock,
  std::derived_from<myqueue::Queue<Connection<RequestType>>> Q = myqueue::SPSCQueue<Connection<RequestType>, 128>,
  std::derived_from<Network<RequestType, Q>> NetworkT = Network<RequestType, Q>
>
class BaseService {
  ConfigT cfg;
  Q network_queue;
  NetworkT net;
  Logger logger;
  PathHandler<RequestType> ph;


  public:
  BaseService(ConfigT _cfg):
    cfg(_cfg),
    network_queue(),
    net(cfg, network_queue)
  { }
};






class PubsubWorker: public BaseService<PubsubConfig> {
  public:
  PubsubWorker():
    BaseService<PubsubConfig>(PubsubConfig(Config::from_file("config.json")))
  {}
};


class Pubsub {
  PubsubConfig config;
  public:

  Pubsub() {

  }

};




template<
std::derived_from<Clock> ClockT = SystemClock,
std::derived_from<Config> ConfigT = Config
>
class Client {
  public:
  
  ConfigT config;


  Client() {
    config.init();

  }

  Fd get_fd(Endpoint ep) {
    Fd fd;

    addrinfo hints{}, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family   = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int err = getaddrinfo(ep.host, std::to_string(ep.port).c_str(), &hints, &res);
    if (err != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(err));
      throw std::runtime_error("cannot create client (get addr info)");
    }

    for (addrinfo *p = res; p; p = p->ai_next) {
        fd = Fd(socket(p->ai_family, p->ai_socktype, p->ai_protocol));
        if (fd.invalid()) continue;
        if (connect(fd.get(), p->ai_addr, p->ai_addrlen) == 0) break;
        close(fd.get());
        fd = Fd();
    }
    freeaddrinfo(res);

    if (fd.invalid()) {
      fprintf(stderr, "[%s:%d] connect failed\n", __FILE__, __LINE__);
      throw std::runtime_error("cannot create client");
    }

    return fd;
  }

};


template<
std::derived_from<Clock> ClockT = SystemClock,
typename T = std::string
>
class Producer: Client<ConfigT = PubsubConfig> {
  PubsubWorker config;

  Producer() {


  }

  void publish(std::string str) {



  }

};

int main() {


}
