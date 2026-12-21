#pragma once

#include <format>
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
  static std::unordered_map<std::string, STFileLogger> loggers;
  // TODO: is unordered_map mulitthreaded?

  STFileLogger(std::ofstream _out): out(_out) {};
  std::ofstream out;

  public:

    static STFileLogger new(std::string path) { // TODO: wtf is going on here
      if (STFILELogger::loggers.find(path) == STFILELogger.loggers.end()) {
        loggers[path] = STFILELogger(ofstream(path));
      }
      return loggers[path];
    }

    template<typename... Args>
    void log(std::format_string<Args...> fmt, Args&&... args) {
      out << std::format(fmt, std::forward<Args>(args)...) << '\n'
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
      out << std::format(fmt, std::forward<Args>(args)...) << '\n'
    }

};



