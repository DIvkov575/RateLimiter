// HTTP 1.0 basic serde implementation
#pragma once

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>


namespace method {
  struct POST {};
  struct GET {};
  struct OTHER {
    std::string data;
  };
  using Method = std::variant<POST, GET, OTHER>;

  inline std::string to_string(const Method& m) {
    if (std::holds_alternative<POST>(m)) return "POST";
    if (std::holds_alternative<GET>(m)) return "GET";
    return std::get<OTHER>(m).data;
  }

  inline Method from(const std::string& sv) {
    if (sv == "POST") return POST{};
    if (sv == "GET") return GET{};
    return OTHER{sv};
  }
}

namespace http_detail {
  inline std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
  }

  inline std::string trim(std::string s) {
    size_t a = s.find_first_not_of(" \t");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t");
    return s.substr(a, b - a + 1);
  }
}

class Request {
 public:
  using Headers = std::unordered_map<std::string, std::string>;

 private:
  method::Method method_ = method::OTHER{};
  std::string request_uri_;
  std::string http_version_ = "HTTP/1.0";
  Headers headers_;
  std::string body_;

 public:
  Request() = default;
  Request(
      method::Method m,
      std::string uri,
      Headers headers = {},
      std::string body = "",
      std::string version = "HTTP/1.0"
      ):
      method_(std::move(m)),
      request_uri_(std::move(uri)),
      http_version_(std::move(version)),
      body_(std::move(body)) {
    for (auto& [k, v] : headers) headers_[http_detail::lower(k)] = std::move(v);
  }

  std::string to_string() const {
    std::string out = method::to_string(method_) + " " + request_uri_ + " " + http_version_ + "\r\n";
    for (const auto& [k, v] : headers_) out += k + ": " + v + "\r\n";
    if (!body_.empty() && !headers_.contains("content-length"))
      out += "content-length: " + std::to_string(body_.size()) + "\r\n";
    out += "\r\n" + body_;
    return out;
  }

  std::string path() const { return request_uri_.substr(0, request_uri_.find('?')); }

  std::string query() const {
    size_t p = request_uri_.find('?');
    return p == std::string::npos ? "" : request_uri_.substr(p + 1);
  }

  const method::Method& method() const { return method_; }
  const std::string& uri() const { return request_uri_; }
  const std::string& version() const { return http_version_; }
  const std::string& body() const { return body_; }
  std::optional<std::string> header(const std::string& k) const {
    auto it = headers_.find(http_detail::lower(k));
    if (it == headers_.end()) return std::nullopt;
    return it->second;
  }
};


class RequestFactory {
 public:
  static constexpr size_t MAX_LINE = 8192;
  static constexpr size_t MAX_HEADERS = 100;
  static constexpr size_t MAX_BODY = 1 << 20;

 private:
  enum Section { REQUEST_LINE, HEADERS, BODY, DONE };

  method::Method method_ = method::OTHER{};
  std::string request_uri_;
  std::string http_version_;
  Request::Headers headers_;
  std::string body_;

  size_t content_length_ = 0;
  Section section_ = REQUEST_LINE;
  std::string buffer_;

  static std::optional<std::string> take_line(std::string& buf) {
    size_t pos = buf.find('\n');
    if (pos == std::string::npos) return std::nullopt;
    std::string line = buf.substr(0, pos);
    buf.erase(0, pos + 1);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
  }

 public:
  RequestFactory set_body(std::string body) {
    body_ = std::move(body);
    return *this;
  }
  template<typename... Headers>
  RequestFactory set_headers(Headers... headers) {
    ((headers_[std::move(headers.first)] = std::move(headers.second)), ...);
    return *this;
  }
  RequestFactory set_header(std::string key, std::string value) {
    headers_[std::move(key)] = std::move(value);
    return *this;
  }
  RequestFactory set_uri(std::string uri) {
    request_uri_ = std::move(uri);
    return *this;
  }
  RequestFactory set_method(method::Method method) {
    method_ = std::move(method);
    return *this;
  }



  static std::optional<Request> parse(const std::string& message) {
    RequestFactory f;
    if (f.append(message) != 0 || !f.complete()) return std::nullopt;
    return f.build();
  }

  int append(const std::string& m) {
    if (section_ == DONE) return m.empty() ? 0 : -1;
    buffer_ += m;

    while (section_ != DONE) {
      if (section_ == BODY) {
        if (buffer_.size() < content_length_) return 0;
        body_ = buffer_.substr(0, content_length_);
        buffer_.erase(0, content_length_);
        section_ = DONE;
        break;
      }

      auto line = take_line(buffer_);
      if (!line) return buffer_.size() > MAX_LINE ? -1 : 0;
      if (line->size() > MAX_LINE) return -1;

      if (section_ == REQUEST_LINE) {
        std::istringstream ss(*line);
        std::string m_str;
        std::string extra;
        if (!(ss >> m_str >> request_uri_ >> http_version_) || (ss >> extra)) return -1;
        if (http_version_.rfind("HTTP/", 0) != 0) return -1;
        method_ = method::from(m_str);
        section_ = HEADERS;
      } else if (section_ == HEADERS) {
        if (line->empty()) {
          section_ = content_length_ > 0 ? BODY : DONE;
          continue;
        }
        size_t pos = line->find(':');
        if (pos == std::string::npos) return -1;
        std::string key = http_detail::lower(http_detail::trim(line->substr(0, pos)));
        std::string val = http_detail::trim(line->substr(pos + 1));
        if (key.empty() || headers_.size() >= MAX_HEADERS) return -1;
        if (key == "content-length") {
          if (val.empty() || val.find_first_not_of("0123456789") != std::string::npos) return -1;
          errno = 0;
          unsigned long n = std::strtoul(val.c_str(), nullptr, 10);
          if (errno != 0 || n > MAX_BODY) return -1;
          content_length_ = n;
        }
        headers_[key] = val;
      }
    }
    return 0;
  }

  bool complete() const { return section_ == DONE; }

  Request force_build() {
    Request r(std::move(method_), std::move(request_uri_), std::move(headers_), std::move(body_),
              std::move(http_version_));
    *this = RequestFactory{};
    return r;
  }
  Request build() {
    if (!complete()) throw std::logic_error("RequestFactory::build before complete");
    return force_build();
  }
};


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


template<>
struct std::formatter<Response> : std::formatter<std::string> {
  auto format(const Response& r, auto& ctx) const {
    return std::formatter<std::string>::format(r.to_string(), ctx);
  }
};
