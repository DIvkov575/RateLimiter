#pragma once

#include <format>
#include <fstream>
#include <memory>
#include <string>
#include <iostream>
#include <istream>
#include <utility>
#include <unordered_map>
#include <mutex>


class Logger {
  public:
  // template<typename... Args>
  // virtual void log(std::format_string<Args...> fmt, Args&&... args) = 0;
};


class CoutLogger: Logger {
  public:
  template<typename... Args>
  void log(std::format_string<Args...> fmt, Args&&... args) {
    std::cout << std::format(fmt, std::forward<Args>(args)...) << '\n';
  }
};


 
class STFileLogger: Logger {
  static inline std::unordered_map<std::string, std::shared_ptr<STFileLogger>> loggers;
  std::ofstream out;

  explicit STFileLogger(const std::string& path): out(path) {}

  public:
    static STFileLogger& create(const std::string& path) {
      auto& slot = loggers[path];
      if (!slot) slot = std::shared_ptr<STFileLogger>(new STFileLogger(path));
      return *slot;
    }

    template<typename... Args>
    void log(std::format_string<Args...> fmt, Args&&... args) {
      out << std::format(fmt, std::forward<Args>(args)...) << '\n';
    }

};
class MTFileLogger: Logger {
  public:
    std::ofstream out;
    std::mutex mtx;

    MTFileLogger(std::string path) {
      out = std::basic_ofstream<char>(path);
    }

    template<typename... Args>
    void log(std::format_string<Args...> fmt, Args&&... args) {
      std::lock_guard<std::mutex> guard(mtx);
      out << std::format(fmt, std::forward<Args>(args)...) << '\n';
    }

};

