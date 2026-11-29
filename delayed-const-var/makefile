# make sure boost libraries are installed first
# sudo apt install libboost-all-dev

BOOST_INCLUDE := /usr/include
BOOST_LIBRARY := /usr/lib/x86_64-linux-gnu

BUILD_DIR := build
SOURCE_DIR := src
TEST_DIR := tests
INCLUDES_DIRS := headers $(BOOST_INCLUDE)
LIBRARY_DIRS := $(BOOST_LIBRARY)

CC := g++
CFLAGS := -std=gnu++20 -Wall -Wextra -Werror -Wpedantic -g3
INCLUDE_FLAGS := $(INCLUDES_DIRS:%=-I %)
LIBRARY_FLAGS := -lboost_program_options $(LIBRARY_DIRS:%=-L %)
TEST_LIBRARY_FLAGS := -lCatch2Main -lCatch2

TARGET := $(BUILD_DIR)/$(shell basename $(shell pwd))
TEST_TARGET := $(BUILD_DIR)/run_tests

SOURCES := $(shell find $(SOURCE_DIR) -name '*.cpp')
OBJECTS := $(SOURCES:$(SOURCE_DIR)/%.cpp=$(BUILD_DIR)/%.o)

# Filter out main.o so it doesn't collide with Catch2Main
APP_OBJECTS := $(filter-out $(BUILD_DIR)/main.o, $(OBJECTS))

TEST_SOURCES := $(shell find $(TEST_DIR) -name 'Test*.cpp')
TEST_OBJECTS := $(TEST_SOURCES:$(TEST_DIR)/%.cpp=$(BUILD_DIR)/$(TEST_DIR)/%.o)

# Link object files into final executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LIBRARY_FLAGS)

# Link test object files with non-main app objects and Catch2
$(TEST_TARGET): $(TEST_OBJECTS) $(APP_OBJECTS)
	@mkdir -p $(@D)
	$(CC) $(TEST_OBJECTS) $(APP_OBJECTS) -o $@ $(LIBRARY_FLAGS) $(TEST_LIBRARY_FLAGS)

# Compile each .cpp file into a .o file
$(BUILD_DIR)/%.o: $(SOURCE_DIR)/%.cpp
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@ $(INCLUDE_FLAGS)

# Compile each .cpp file in tests/ into a .o file
$(BUILD_DIR)/$(TEST_DIR)/%.o: $(TEST_DIR)/%.cpp
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@ $(INCLUDE_FLAGS)

all: $(TARGET)

run: all
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all run clean