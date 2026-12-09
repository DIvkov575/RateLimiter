
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "../lib.hpp"

using MessageType = Request;
using Q = myqueue::NaiveQueue<MessageType>;



template<typename msgT>
class PathHandler {
  class Node {
    void * function = nullptr;
    std::unordered_map<std::string, Node> children;
  };

  void register_handle(std::string path, void * function_ptr) {


  }

  void * handle_path(std::string path, msgT msg);



};


class Service {
  Config cfg;
  Q queue;
  Network<MessageType, Q> net;

  // PAXOS methods ...
  // health check

  
  // default for leader
  // default for follower

  Service() {
  cfg = Config::from_file("config.json");   // throws on bad config
  net = Network<MessageType, Q>(cfg, queue);
  net.start_polling_thread();

  PathHandler ph;
  ph.register_handle("");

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
