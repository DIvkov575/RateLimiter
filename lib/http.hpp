// HTTP 1.0 basic serde implementation

#include<string>
#include <variant>





namespace method {
  class POST {};
  class GET {};
  class OTHER {
    std::string data;
    OTHER(std::string _data): data(_data) {};
  };
  using Method = std::variant<POST, GET, OTHER>;
}


class Request {
  size_t line;

  std::string buffer;
  public:

  int append()
};





