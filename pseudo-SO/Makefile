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
	src/gerenciador_memoria.cpp src/gerenciador_recursos.cpp \
	parsers/input_parser.cpp

# Testes do sistema de arquivos
ARQUIVOS_TEST_TARGET := $(BUILD_DIR)/teste_arquivos$(EXEEXT)
ARQUIVOS_TEST_SOURCES := tests/teste_arquivos.cpp src/arquivos.cpp \
	parsers/files_parser.cpp

.PHONY: all test test_dispatcher test_arquivos clean

all: $(TARGET)

test: test_dispatcher test_arquivos

test_dispatcher: $(TEST_TARGET)
	$(TEST_TARGET)

test_arquivos: $(ARQUIVOS_TEST_TARGET)
	$(ARQUIVOS_TEST_TARGET)

$(TARGET): $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) -o $@

$(TEST_TARGET): $(TEST_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_SOURCES) -o $@

$(ARQUIVOS_TEST_TARGET): $(ARQUIVOS_TEST_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(ARQUIVOS_TEST_SOURCES) -o $@

$(BUILD_DIR):
	mkdir -p "$@"

clean:
	rm -rf "$(BUILD_DIR)"
