
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <string_view>
#include <ranges>
#include <functional>

#include "../lib.hpp"

using MessageType = Request;
using Q = myqueue::NaiveQueue<MessageType>;



// single threaded class to route call path to correct function
// static path handling, returns function corresponding to longest suffix
template<typename msgT>
requires std::derived_from<msgT, Request>
class PathHandler {
  private:
    using F = std::function<void(const msgT&)>;

    class Node {
      F function = nullptr;
      std::unordered_map<std::string, std::unique_ptr<Node>> children;
    };

    std::unique_ptr<Node> root;

  public:
    PathHandler(): root(std::make_unique<Node>()) {};

    std::expected<void, std::string> register_handle(std::string path, F f) {
      Node& cur = *root;
      
      for (auto piece: path | std::views::split('/')) {
        if (root.children.find(piece) == root.children.end()) {
          root.children[piece] = std::make_unique<Node>();
        }
        cur = root.children[piece];
      }

      if (cur.function != nullptr) {
        return std::unexpected(format("{} handle already registered", path));
      } else {
        cur.function = f;
        return {};
      }
    }

    // TODO: it might be good to indicate which hadnler/path was matched
    std::expected<F, std::string> get(std::string path, msgT msg) {
      Node& cur = *root;
      
      for (auto piece: path | std::views::split('/')) {
        if (root.children.find(piece) == root.children.end()) { break; }
        cur = root.children[piece];
      }

      if (cur.function != nullptr) {
        return std::unexpected(format("no handler registered for path", path));
      } else {
        return cur.function;
      }
    }
};


struct PaxosState {

};

template<typename ClockT = SystemClock>
requires std::derived_from<ClockT, Clock>
class Service {
  Config cfg;
  Q queue;
  Network<MessageType, Q> net;
  Logger logger;

  // PAXOS methods ...
  // health check
  
  // default for leader
  // default for follower

  static void health_handler(MessageType msg) {
    // send response

  }

  public:
  Service():
    cfg(Config::from_file("config.json")),
    queue(),
    net(cfg, queue)
  {

  net.start_polling_thread();

  PathHandler<MessageType> ph;
  unwrap(ph.register_handle("/health", health_handler));
  unwrap(ph.register_handle("/paxos", health_handler));

  bool routing_on = true;
  std::thread router_thread = std::thread([this]() {
    while (routing_on) {
      if (auto msg = queue.consume()) {
        ph.handle_path(msg.path, msg)();
      }
    }
  });


  }

};






int main() {


}
