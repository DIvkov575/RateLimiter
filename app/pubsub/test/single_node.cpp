#include "../pubsub_client.hpp"
#include "../pubsub_server.hpp"
#include <pthread.h>



int main() {
  PubsubConfig cfg;
  cfg.kte.emplace("", Endpoint("0.0.0.0:8080"));
  std::cout << cfg.kte.size() << std::endl;

  std::atomic<bool> run_server = true;

  auto client_code = [&](){
      ProducerClient<> pclient(cfg);
      pclient.publish("test message", "bullshti");
  };
  auto server_code = [&](){
      LoggingService server;
      while (run_server) {}
  };

  std::thread t2(server_code);
  std::thread t1(client_code);
  if (t1.joinable()) t1.join();
  run_server.store(false);
  if (t2.joinable()) t2.join();

}
