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



