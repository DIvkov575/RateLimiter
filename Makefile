CXX := clang++
CXXFLAGS := -std=c++23 -Wall -Wextra -O2 -Ilib
LDFLAGS := -pthread

ifdef DEBUG
	CXXFLAGS += -DDEBUG -g -O0
endif

TESTS := queue ratelimiter consistent_hash http
RUN := $(addprefix run-test/, $(TESTS)) 
.PHONY: all clean run test $(RUN)

all: main service

main: main.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

service: service.cpp $(wildcard lib/*.hpp lib/*/*.hpp)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

test_service: test_service.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

# test/queue: test/queue.cpp $(wildcard lib/*.hpp lib/*/*.hpp)
# 	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)
#
# test/ratelimiter: test/ratelimiter.cpp $(wildcard lib/*.hpp lib/*/*.hpp)
# 	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)
test/%: test/%.cpp $(wildcard lib/*.hpp lib/*/*.hpp)
	$(CXX) $(CXXFLAGS) $< -o $@ && ./$@

$(RUN): run-test/%: test/%
	./$<

test: test/queue test/ratelimiter test/consistent_hash test/http
	./test/queue
	./test/ratelimiter
	./test/consistent_hash
	./test/http

run: main
	./main

clean:
	rm -rf main service test_service test/queue test/ratelimiter test/consistent_hash test/http *.dSYM test/*.dSYM
