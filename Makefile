CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude

BUILD_DIR ?= build
SOURCES := $(wildcard src/*.cpp parsers/*.cpp)
HEADERS := $(wildcard include/*.hpp include/*/*.hpp)

ifeq ($(OS),Windows_NT)
EXEEXT := .exe
else
EXEEXT :=
endif

TARGET := $(BUILD_DIR)/dispatcher$(EXEEXT)
TEST_TARGET := $(BUILD_DIR)/test_dispatcher$(EXEEXT)
TEST_SOURCES := tests/test_dispatcher.cpp src/dispatcher.cpp \
	src/controlador_admissao.cpp src/escalonador.cpp src/filas.cpp \
	src/gerenciador_memoria.cpp src/gerenciador_recursos.cpp

.PHONY: all test clean

all: $(TARGET)

test: $(TEST_TARGET)
	$(TEST_TARGET)

$(TARGET): $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) -o $@

$(TEST_TARGET): $(TEST_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_SOURCES) -o $@

$(BUILD_DIR):
ifeq ($(OS),Windows_NT)
	if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
else
	mkdir -p "$@"
endif

clean:
ifeq ($(OS),Windows_NT)
	if exist "$(BUILD_DIR)" rmdir /S /Q "$(BUILD_DIR)"
else
	rm -rf "$(BUILD_DIR)"
endif
