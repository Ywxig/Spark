.PHONY: all build run clean deps json
.DEFAULT_GOAL := build

CXX      := g++
INCL_DIR := src/includes
CXXFLAGS := -Wall -Wextra -std=c++17

DIST_DIR := dist
TARGET   := $(DIST_DIR)/main
LIBJSON  := $(DIST_DIR)/libjson.a
JSON_OBJ := $(DIST_DIR)/json_lib.o
JSON_SRC := src/json_lib.cpp

SRCS     := main.cpp $(filter-out $(JSON_SRC),$(wildcard src/*.cpp src/core/*.cpp))
HDRS     := $(wildcard $(INCL_DIR)/*.hpp src/core/includes/*.hpp)

JSON_HPP := $(INCL_DIR)/json.hpp

# make all — полностью пересобирает json и программу.
all: deps json $(TARGET) assets
	@echo "Сборка завершена."

# Обычный make — собирает только код программы, используя уже
# собранную статическую библиотеку $(LIBJSON). Библиотека json
# пересобирается только если её ещё нет или изменился её источник.
build: deps $(TARGET)
	@echo "Сборка программы завершена."

# Принудительная пересборка статической библиотеки json.
json:
	@rm -f $(LIBJSON) $(JSON_OBJ)
	@$(MAKE) --no-print-directory $(LIBJSON)

deps: | $(INCL_DIR)
	@if [ ! -f $(JSON_HPP) ]; then \
		echo "Скачиваем json.hpp..."; \
		curl -L -o $(JSON_HPP) https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp; \
	fi

$(INCL_DIR):
	mkdir -p $(INCL_DIR)

$(DIST_DIR):
	mkdir -p $(DIST_DIR)

# Статическая библиотека nlohmann/json.
$(LIBJSON): $(JSON_SRC) $(JSON_HPP) | $(DIST_DIR)
	$(CXX) $(CXXFLAGS) -c $(JSON_SRC) -o $(JSON_OBJ)
	ar rcs $(LIBJSON) $(JSON_OBJ)

# Программа линкуется с уже готовой статической библиотекой json.
$(TARGET): $(SRCS) $(HDRS) $(LIBJSON) | $(DIST_DIR)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) -L$(DIST_DIR) -ljson

assets: | $(DIST_DIR)
	@mkdir -p $(DIST_DIR)/Templates
	@cp src/config.json $(DIST_DIR)/
	@cp -r Templates/. $(DIST_DIR)/Templates/

run: all
	@echo "Building is done"

clean:
	rm -rf $(DIST_DIR)
