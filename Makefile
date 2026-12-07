CC ?= cc
AR ?= ar
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Werror -pedantic
CPPFLAGS ?= -Iinclude

BUILD_DIR := build
LIB := $(BUILD_DIR)/libsensory.a
OBJ := $(BUILD_DIR)/sensory.o
TEST := $(BUILD_DIR)/test_conformance

.PHONY: all test clean

all: $(LIB)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(OBJ): src/sensory.c include/sensory.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(LIB): $(OBJ)
	$(AR) rcs $@ $^

$(TEST): tests/test_conformance.c $(LIB) include/sensory.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_conformance.c $(LIB) -o $@

test: $(TEST)
	./$(TEST)

clean:
	rm -rf $(BUILD_DIR)
