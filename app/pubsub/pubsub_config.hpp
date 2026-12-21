#pragma once

#include "../lib.hpp"

template<
typename keyT = std::string
>
class PubsubConfig: public Config {
  public:
  class ClientRepr {
    public:
    bool is_producer = true;
    Endpoint endpoint;
    ClientRepr(bool _is_producer, Endpoint&& ep):
      is_producer(_is_producer),
      endpoint(ep) {};
    ClientRepr(bool _is_producer, std::string str): 
      is_producer(_is_producer),
      endpoint(str) {};
  };

  std::vector<Endpoint> workers;
  std::unordered_map<keyT, Endpoint> kte; // maps order_by key -> shard/endpoint
  std::vector<ClientRepr> producers;
  std::vector<ClientRepr> consumers;


  PubsubConfig() = default;
  PubsubConfig(Config base): Config(std::move(base)) {}
};
