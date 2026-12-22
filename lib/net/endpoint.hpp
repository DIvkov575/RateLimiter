#pragma once

#include <cstdint>
#include <string>

class Endpoint {
  public:
  std::string host;
  uint16_t port;

  Endpoint(const Endpoint&) = default;
  Endpoint(Endpoint&&) = default;
  Endpoint& operator=(const Endpoint&) = default;
  Endpoint& operator=(Endpoint&&) = default;
  Endpoint(std::string _host, std::string _port):
    host(_host),
    port(stoi(_port)) { }
  Endpoint(std::string str) {
    size_t c = str.find(":");
    host = str.substr(0,c);
    port = stoi(str.substr(c+1));
  }

  std::string to_string() {
    return host + ":" + std::to_string(port);
  }

};
