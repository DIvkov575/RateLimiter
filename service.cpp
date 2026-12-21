#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "lib.hpp"

using Q = myqueue::NaiveQueue<Connection<Request>>;

int main() {
  BaseServiceConfig cfg = BaseServiceConfig::from_file("config.json");

  Q queue;
  Network<Request, Q> net(cfg, queue);
  net.start_polling_thread();

  while (true) {
    if (auto conn = queue.consume()) {
      std::cout << conn->req.to_string() << std::flush;
      conn->fd.write(Response::status200("ok").to_string());
    } else {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }
}
