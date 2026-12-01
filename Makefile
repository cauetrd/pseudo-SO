# Compilador e flags: só a biblioteca padrão do C++17, como pede o enunciado
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -O2
CPPFLAGS += -Iinclude

# Todo .cpp em src/ vira um .o em build/
FONTES   := $(wildcard src/*.cpp)
OBJETOS  := $(FONTES:src/%.cpp=build/%.o)

.PHONY: all clean

all: dispatcher

# Executável final: ./dispatcher processes.txt files.txt string.txt
dispatcher: $(OBJETOS)
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: src/%.cpp
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf build dispatcher
