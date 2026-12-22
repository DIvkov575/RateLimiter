#pragma once

#include <format>
#include <fstream>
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


class CoutLogger: public Logger {
  public:
  template<typename T>
  static CoutLogger create(T) {
    return create();
  }
  static CoutLogger create() {
    return CoutLogger();
  }

  template<typename... Args>
  void log(std::format_string<Args...> fmt, Args&&... args) {
    std::cout << std::format(fmt, std::forward<Args>(args)...) << '\n';
  }
};

 
class STFileLogger: public Logger {
  static inline std::unordered_map<std::string, STFileLogger> loggers;
  std::ofstream out;

  public:
    explicit STFileLogger(const std::string& path): out(path) {}

    static STFileLogger& create() {
      return create("default.log");
    }
    static STFileLogger& create(const std::string& path) {
      return loggers.try_emplace(path, path).first->second;
    }

    template<typename... Args>
    void log(std::format_string<Args...> fmt, Args&&... args) {
      out << std::format(fmt, std::forward<Args>(args)...) << '\n';
    }

};
class MTFileLogger: public Logger {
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

