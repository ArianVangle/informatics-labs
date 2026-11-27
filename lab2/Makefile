CXX = g++
WX_FLAGS = $(shell wx-config --cxxflags)
WX_LIBS = $(shell wx-config --libs core,base)
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra $(WX_FLAGS)
SANFLAGS = -std=c++20 -g -fsanitize=address,undefined $(WX_FLAGS)

LAB1 = ../lab1/src
SOURCES = $(wildcard src/*.cpp src/*/*.cpp tests/*.cpp) $(LAB1)/string/TraversalFormat.cpp $(LAB1)/ui/Console.cpp
HEADERS = $(wildcard src/*/*.hpp tests/*.hpp $(LAB1)/*/*.hpp)

all: build/app

build:
	mkdir -p build

build/app: $(SOURCES) $(HEADERS) | build
	$(CXX) $(CXXFLAGS) $(SOURCES) -o build/app $(WX_LIBS)

run: build/app
	./build/app

console: build/app
	./build/app console

test: build/app
	./build/app tests

benchmark: build/app
	./build/app benchmark

sanitize: | build
	$(CXX) $(SANFLAGS) $(SOURCES) -o build/app_asan $(WX_LIBS)
	./build/app_asan tests

clean:
	rm -rf build

.PHONY: all run console test benchmark sanitize clean
