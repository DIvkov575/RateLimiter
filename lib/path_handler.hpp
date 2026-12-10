#pragma once
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <string_view>
#include <ranges>
#include <functional>

#include "../lib.hpp"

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
