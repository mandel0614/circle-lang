CXXFLAGS ?= -O2
SOURCES := src/main.cpp src/frontend.cpp src/runtime.cpp src/compiler.cpp
OBJECTS := $(patsubst src/%.cpp,build/%.o,$(SOURCES))

.PHONY: all test
all: build/circle

build/circle: $(OBJECTS)
	$(CXX) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -ffp-contract=off -Wall -Wextra -Wpedantic -MMD -MP -c $< -o $@

build:
	mkdir -p $@

test: build/circle
	sh tests/cli.sh ./build/circle

-include $(OBJECTS:.o=.d)
