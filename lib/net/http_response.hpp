// HTTP 1.0 response serializer
#pragma once

#include <map>
#include <string>
#include <utility>

class Response {
  int status;
  std::string reason;
  std::map<std::string, std::string> headers;
  std::string body;

 public:
  Response(int _status, std::string _reason, std::string _body = "")
      : status(_status), reason(std::move(_reason)), body(std::move(_body)) {}

  static Response status200(std::string body = "") { return {200, "OK", std::move(body)}; }
  static Response status404() { return {404, "Not Found"}; }
  static Response status429() { return {429, "Too Many Requests"}; }

  void set_header(std::string k, std::string v) { headers[std::move(k)] = std::move(v); }

  std::string to_string() const {
    std::string out = "HTTP/1.0 " + std::to_string(status) + " " + reason + "\r\n";
    for (const auto& [k, v] : headers) out += k + ": " + v + "\r\n";
    out += "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n";
    out += body;
    return out;
  }
};
