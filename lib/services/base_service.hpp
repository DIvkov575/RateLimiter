#pragma once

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

    STFileLogger logger = STFileLogger::new("test.log");
    bool work_consume = true;
    std::thread work_consumer;
    


  LoggingService():
  BaseService([]()->BaseServiceConfig{ BaseServiceConfig cfg(); cfg.port = 8080; return cfg; }())
  // fucking lsp needs to kys thsi shit works
  {
    work_consumer = std::thread([&](){
      while (work_consume) {
        log_work_queue();
      }
    });

  }

  void log_work_queue() {
    Connection<RequestType> connection = network_queue.consume().value();
    Request& req = connection.req;
    Fd& fd = connection.fd;

    logger.log(req.path, req.body);

    fd.write("test response iglol");
    fd.~Fd(); 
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
