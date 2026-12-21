#pragma once

#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
#include <unordered_map>

#include "json.hpp"


class Config {
  public:
  // std::unordered_map<std::string,std::string> properties;
  json::Value raw;

  Config() = default;
  Config(json::Value&& js) {
    raw = std::move(js);
  }


  static Config from_file(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open " + path);
    return Config(json::parse({std::istreambuf_iterator<char>(f), {}}));
  }
  static Config init() { return from_file("config.json"); }
};

class BaseServiceConfig: public Config {
  public:
  uint16_t port = 8080;

  BaseServiceConfig() = default;
  BaseServiceConfig(json::Value&& js) {
    raw = std::move(js);
    if (raw.contains("port")) port = static_cast<uint16_t>(raw["port"].as<double>());
  }

  static BaseServiceConfig from_file(const std::string& path) {
    return BaseServiceConfig(std::move(Config::from_file(path).raw));
  }

};

// struct Value;
// using Array  = std::vector<Value>;
//
// class Value {
//   std::variant<std::string, Array, uint64_t> val;
//
//   const Value& operator[](const std::string& k) const { return as<Object>().at(k); }
//   bool contains(const std::string& k) const { return std::holds_alternative<Object>(v) && as<Object>().count(k); }
// };
//
//
// class Config {
//   public:
//   std::unordered_map<
// }
