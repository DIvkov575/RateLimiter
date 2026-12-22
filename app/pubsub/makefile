CXX := clang++
CXXFLAGS := -std=c++23 -Wall -Wextra -O2 -Ilib -pthread
LDFLAGS := -pthread

ifdef DEBUG
	CXXFLAGS += -DDEBUG -g -O0 -fno-omit-frame-pointer
endif

TESTS := single_node

test/%: test/%.cpp $(wildcard ../../lib/*.hpp ../../lib/*/*.hpp)
	$(CXX) $(CXXFLAGS) $< -o $@ && ./$@
