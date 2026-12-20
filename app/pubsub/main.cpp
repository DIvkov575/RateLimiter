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

  Client(): config(Config::from_file("config.json")) {}
};


template<
std::derived_from<Clock> ClockT = SystemClock,
typename T = std::string
>
class Producer: public Client<ClockT, PubsubConfig> {
  public:
  Producer() = default;

  void publish(const std::string& topic, const std::string& order_key, const std::string& body) {
    const auto& nodes = this->config.downstream;
    if (nodes.empty()) throw std::runtime_error("no downstream nodes configured");
    Endpoint ep(nodes[myhash::fnv1a_string(order_key) % nodes.size()]);

    Request req(method::POST{}, "/" + topic,
                {{"Host", ep.host}, {"X-Order-Key", order_key}}, body);

    send_all(connect_to(ep.host, ep.port), req.to_string());
  }
};

int main() {


}
