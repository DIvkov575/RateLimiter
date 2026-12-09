
// HTTP 1.0 basic serde implementation
#pragma once

#include<string>
#include <variant>
#include <optional>
#include <string_view>
#include <unordered_map>





namespace method {
  class POST {};
  class GET {};
  class OTHER {
    std::string data;
    OTHER(std::string _data): data(_data) {};
  };
  using Method = std::variant<POST, GET, OTHER>;
  
  auto from = [](std::string sv) -> Method{
    if (sv == "POST") {
      return method::POST;
    } else if (sv == "GET") {
      return method::POST;
    } else {
      return method::OTHER(sv);
    }
  };
};




class Request {
  method::Method method;
  std::string request_uri;
  std::string http_version;

  std::unordered_map<std::string, std::string> headers;

  size_t bytes = 0;
  size_t section = 0;
  std::string buffer;
  public:


  std::optional<std::string> take_line(std::string& buf) {
    size_t pos = buf.find('\n');
    if (pos == std::string::npos) return std::nullopt;

    std::string line = buf.substr(0, pos);
    buf.erase(0, pos+1);
    return line;
  }



  int append(std::string m) {
    buffer += m;

    if (section == 3) {
      if bytes

    }


    std::string line;
    while (line = take_line(buffer)) {
      if (section == 0) {
        if (line == std::nullopt) {
          return -1;
        }
        method = method::from(line)
      } else if (section == 1) {
        if (line == std::nullopt) {
          return -1;
        } else if (line == "") { // break between 
          ++section;
          continue;
        }

        size_t pos = line.find(":");
        headers[line.substr(0, pos)] = std::move(line.substr(pos+1)); // 2nd param?
      }


    }
  }


  bool complete() {
    return section == 4;
  }
};



class Response {

  Response status200() {

  }
  
  
};

