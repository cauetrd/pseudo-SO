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

# Testes do sistema de arquivos: todas as fontes menos o main do despachante
TEST_SOURCES := tests/teste_arquivos.cpp $(filter-out src/main.cpp,$(SOURCES))
TEST_TARGET := $(BUILD_DIR)/teste_arquivos$(EXEEXT)

.PHONY: all clean teste

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) -o $@

$(TEST_TARGET): $(TEST_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_SOURCES) -o $@

teste: $(TEST_TARGET)
ifeq ($(OS),Windows_NT)
	.\$(BUILD_DIR)\teste_arquivos$(EXEEXT)
else
	./$(TEST_TARGET)
endif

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
