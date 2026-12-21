#pragma once

#include <atomic>
#include <chrono>
#include <concepts>
#include <system_error>
#include <thread>

#include "../../lib.hpp"

using RequestType = Request;

template<
  std::derived_from<BaseServiceConfig> ConfigT = BaseServiceConfig,
  std::derived_from<Clock> ClockT = SystemClock,
  std::derived_from<myqueue::Queue<Connection<RequestType>>> Q = myqueue::SPSCQueue<Connection<RequestType>, 128>,
  std::derived_from<Network<RequestType, Q>> NetworkT = Network<RequestType, Q>
>
class BaseService {
  protected:
  ConfigT cfg;
  Q network_queue;
  NetworkT net;
  Logger logger;
  PathHandler<RequestType> ph;

  public:
  BaseService(ConfigT _cfg):
    cfg(_cfg),
    network_queue(),
    net(cfg, network_queue)
  { }
};



// template<
// derived_from<Logger> LoggerT = STFileLogger
// >
class LoggingService: public BaseService<> {
  public:

    STFileLogger& file_logger = STFileLogger::create("test.log");
    std::atomic<bool> work_consume{true};
    std::thread work_consumer;

  LoggingService():
    BaseService<>(BaseServiceConfig())
  {
    net.start_polling_thread();
    work_consumer = std::thread([this]() {
      while (work_consume) {
        log_work_queue();
      }
    });
  }

  ~LoggingService() {
    work_consume = false;
    if (work_consumer.joinable()) work_consumer.join();
  }

  void log_work_queue() {
    auto item = network_queue.consume();
    if (!item) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      return;
    }

    file_logger.log("{} {}", item->req.path(), item->req.body());
    item->fd.write(Response::status200("ok").to_string());
  }

};
//
//
// class TestService: BaseService<> {
//   TestService() {
//
//   }
//
//
//
// };
