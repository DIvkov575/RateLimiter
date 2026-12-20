
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <string_view>
#include <ranges>
#include <functional>

#include "../lib.hpp"

using RequestType = Request;


template<
  std::derived_from<Clock> ClockT = SystemClock,
  std::derived_from<myqueue::Queue<Connection<RequestType>>> Q = myqueue::SPSCQueue<Connection<RequestType>, 128>,
  std::derived_from<Network<RequestType, Q>> NetworkT = Network<RequestType, Q>
>
class BaseService {
  Config cfg;
  Q queue;
  NetworkT net;
  Logger logger;
  PathHandler<RequestType> ph;


  public:
  BaseService():
    cfg(Config::from_file("config.json")),
    queue(),
    net(cfg, queue)
  {

  // net.start_polling_thread();
  // unwrap(ph.register_handle("/health", health_handler));
  // unwrap(ph.register_handle("/paxos", health_handler));
  // bool routing_on = true;
  // std::thread router_thread = std::thread([this]() {
  //   while (routing_on) {
  //     if (auto msg = queue.consume()) {
  //       ph.handle_path(msg.path, msg)();
  //     }
  //   }
  // });
  }

};


enum struct PaxosRole {
  Leader,
  Follower
};
enum class ServiceState {
  Alive,
  Dead,
};
struct PaxosRepr {
  std::chrono::steady_clock::time_point last_pinged;
  std::string address;
  ServiceState state;
};

struct PaxosConfig {

};

template<
std::derived_from<BaseService<>> ServiceT
>
class Paxos {
  std::vector<PaxosRepr> paxos_group;

  Paxos(ServiceT& service, PaxosConfig& paxos_conf) {


  }




};


int main() {


}
