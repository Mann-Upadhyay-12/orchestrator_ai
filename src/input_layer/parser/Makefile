CC = gcc
CFLAGS = -Wall -Wextra -I../../../include
BUILD_DIR = ../../../build

SRC = json_parser.c
TEST_SRC = test_json_parser.c
OBJ = $(BUILD_DIR)/json_parser.o
TEST_OBJ = $(BUILD_DIR)/test_json_parser.o
TEST_EXE = $(BUILD_DIR)/test_json_parser

all: $(TEST_EXE)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_EXE): $(OBJ) $(TEST_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

test: $(TEST_EXE)
	@./$(TEST_EXE)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all test clean
