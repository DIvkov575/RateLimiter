#include "../lib/net/http.hpp"
#include <cassert>
#include <string>

static const std::string GET_REQ =
    "GET /index.html HTTP/1.0\r\n"
    "Host: example.com\r\n"
    "User-Agent:  test \r\n"
    "\r\n";

static const std::string POST_REQ =
    "POST /submit HTTP/1.0\r\n"
    "Content-Length: 11\r\n"
    "\r\n"
    "hello world";

static Request feed(const std::string& s, size_t n) {
  RequestFactory f;
  for (size_t i = 0; i < s.size(); i += n) {
    assert(f.append(s.substr(i, n)) == 0);
  }
  assert(f.complete());
  return f.build();
}

void check_get_whole() {
  Request r = feed(GET_REQ, GET_REQ.size());
  assert(std::holds_alternative<method::GET>(r.method()));
  assert(r.uri() == "/index.html");
  assert(r.version() == "HTTP/1.0");
  assert(r.header("Host") == "example.com");
  assert(r.header("User-Agent") == "test");
  assert(!r.header("Missing"));
  assert(r.body().empty());
}

void check_post_body() {
  Request r = feed(POST_REQ, POST_REQ.size());
  assert(std::holds_alternative<method::POST>(r.method()));
  assert(r.body() == "hello world");
}

void check_other_method() {
  Request r = feed("DELETE /x HTTP/1.0\r\n\r\n", 100);
  auto* o = std::get_if<method::OTHER>(&r.method());
  assert(o && o->data == "DELETE");
}

void check_any_chunk_size() {
  for (size_t n = 1; n <= GET_REQ.size(); ++n) {
    Request r = feed(GET_REQ, n);
    assert(r.uri() == "/index.html");
    assert(r.header("Host") == "example.com");
  }
  for (size_t n = 1; n <= POST_REQ.size(); ++n) {
    Request r = feed(POST_REQ, n);
    assert(r.body() == "hello world");
  }
}

void check_incomplete() {
  RequestFactory r;
  r.append("GET / HTTP/1.0\r\nHost: a");
  assert(!r.complete());
  r.append("\r\n");
  assert(!r.complete());
  r.append("\r\n");
  assert(r.complete());

  RequestFactory p;
  p.append("POST / HTTP/1.0\r\nContent-Length: 5\r\n\r\nab");
  assert(!p.complete());
  p.append("cde");
  assert(p.complete() && p.build().body() == "abcde");
}

void check_malformed() {
  RequestFactory a;
  assert(a.append("GARBAGE\r\n") == -1);
  RequestFactory b;
  assert(b.append("GET / HTTP/1.0\r\nnocolon\r\n") == -1);
}

void check_bare_lf() {
  Request r = feed("GET / HTTP/1.0\nHost: a\n\n", 3);
  assert(r.header("Host") == "a");
}

void check_header_case_insensitive() {
  Request r = feed("GET / HTTP/1.0\r\nhOsT: a\r\n\r\n", 4);
  assert(r.header("Host") == "a");
  assert(r.header("HOST") == "a");
}

void check_query() {
  Request r = feed("GET /a/b?x=1&y=2 HTTP/1.0\r\n\r\n", 5);
  assert(r.path() == "/a/b");
  assert(r.query() == "x=1&y=2");
  Request q = feed("GET /a HTTP/1.0\r\n\r\n", 5);
  assert(q.query().empty());
}

void check_roundtrip() {
  Request r = feed(POST_REQ, 7);
  Request r2 = feed(r.to_string(), 3);
  assert(r2.uri() == "/submit");
  assert(r2.body() == "hello world");
  assert(std::holds_alternative<method::POST>(r2.method()));
}

void check_validation() {
  RequestFactory a;
  assert(a.append("GET / FTP/1.0\r\n") == -1);
  RequestFactory b;
  assert(b.append("GET / HTTP/1.0 extra\r\n") == -1);
  RequestFactory c;
  assert(c.append("POST / HTTP/1.0\r\nContent-Length: abc\r\n") == -1);
  RequestFactory d;
  assert(d.append("POST / HTTP/1.0\r\nContent-Length: -5\r\n") == -1);
  RequestFactory e;
  assert(e.append("POST / HTTP/1.0\r\nContent-Length: 99999999999\r\n") == -1);
  RequestFactory f;
  assert(f.append("GET / HTTP/1.0\r\n: v\r\n") == -1);
}

void check_limits() {
  RequestFactory r;
  assert(r.append(std::string(RequestFactory::MAX_LINE + 10, 'a')) == -1);
  RequestFactory h;
  h.append("GET / HTTP/1.0\r\n");
  int rc = 0;
  for (size_t i = 0; i <= RequestFactory::MAX_HEADERS && rc == 0; ++i)
    rc = h.append("H" + std::to_string(i) + ": v\r\n");
  assert(rc == -1);
}

void check_extra_after_complete() {
  RequestFactory f;
  assert(f.append(GET_REQ) == 0);
  assert(f.append("junk") == -1);
  assert(f.complete());
}

void check_parse_upfront() {
  auto r = RequestFactory::parse(POST_REQ);
  assert(r && r->body() == "hello world" && r->uri() == "/submit");
  assert(!RequestFactory::parse("GET / HTTP/1.0\r\nHost: a"));   // incomplete
  assert(!RequestFactory::parse("GARBAGE\r\n\r\n"));            // malformed
}

void check_build_and_reuse() {
  RequestFactory f;
  f.append(GET_REQ);
  assert(f.build().uri() == "/index.html");
  assert(!f.complete());              // reset
  f.append(POST_REQ);
  assert(f.build().body() == "hello world");
}

void check_construct_directly() {
  Request r(method::POST{}, "/orders", {{"Host", "h"}, {"X-Order-Key", "k"}}, "hello");
  assert(r.header("host") == "h");
  auto back = RequestFactory::parse(r.to_string());
  assert(back && back->body() == "hello" && back->header("X-Order-Key") == "k");
  assert(back->header("content-length") == "5");   // added automatically
}

void check_response_empty() {
  assert(Response::status200().to_string() ==
         "HTTP/1.0 200 OK\r\nContent-Length: 0\r\n\r\n");
}

void check_response_body_and_length() {
  assert(Response::status200("hello").to_string() ==
         "HTTP/1.0 200 OK\r\nContent-Length: 5\r\n\r\nhello");
}

void check_response_status_lines() {
  assert(Response::status404().to_string().starts_with("HTTP/1.0 404 Not Found\r\n"));
  assert(Response::status429().to_string().starts_with("HTTP/1.0 429 Too Many Requests\r\n"));
}

void check_response_headers() {
  auto r = Response::status200("x");
  r.set_header("Content-Type", "text/plain");
  assert(r.to_string() ==
         "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 1\r\n\r\nx");
}

void check_response_multiple_headers_and_length() {
  auto r = Response::status200("abc");
  r.set_header("A", "1");
  r.set_header("B", "2");
  r.set_header("A", "3");  // overwrite
  assert(r.to_string() ==
         "HTTP/1.0 200 OK\r\nA: 3\r\nB: 2\r\nContent-Length: 3\r\n\r\nabc");
}

void check_response_parses_as_message() {
  // body containing CRLFs must not confuse the length
  auto r = Response::status200("a\r\n\r\nb");
  std::string s = r.to_string();
  assert(s.ends_with("Content-Length: 6\r\n\r\na\r\n\r\nb"));
}

int main() {
  check_parse_upfront();
  check_build_and_reuse();
  check_construct_directly();
  check_response_empty();
  check_response_body_and_length();
  check_response_status_lines();
  check_response_headers();
  check_response_multiple_headers_and_length();
  check_response_parses_as_message();
  check_header_case_insensitive();
  check_query();
  check_roundtrip();
  check_validation();
  check_limits();
  check_extra_after_complete();
  check_get_whole();
  check_post_body();
  check_other_method();
  check_any_chunk_size();
  check_incomplete();
  check_malformed();
  check_bare_lf();
}
