CXX = mpicxx

CFLAGS = -Wall -Wextra -g
CXXFLAGS = -Wall -Wextra -g

SRC_DIR = src
BIN_DIR = bin

C_SRCS = $(wildcard $(SRC_DIR)/*.c)
CXX_SRCS = $(wildcard $(SRC_DIR)/*.cpp)

C_BINS = $(patsubst $(SRC_DIR)/%.c, $(BIN_DIR)/%, $(C_SRCS))
CXX_BINS = $(patsubst $(SRC_DIR)/%.cpp, $(BIN_DIR)/%, $(CXX_SRCS))

BINS = $(C_BINS) $(CXX_BINS)

NP ?= 4
ARGS ?=

all: directories $(BINS)

directories:
	@mkdir -p $(BIN_DIR)


$(BIN_DIR)/%: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

run: all
	@if [ -z "$(TARGET)" ]; then \
		echo "Uso: make run TARGET=nombre_del_archivo [NP=4] [ARGS=\"arg1 arg2\"]"; \
	else \
		mpiexec -n $(NP) $(BIN_DIR)/$(TARGET) $(ARGS); \
	fi

clean:
	rm -rf $(BIN_DIR)/*

.PHONY: all directories run clean
