# make sure boost libraries are installed first
# sudo apt install libboost-all-dev

BOOST_INCLUDE := /usr/include
BOOST_LIBRARY := /usr/lib/x86_64-linux-gnu

BUILD_DIR := build
SOURCE_DIR := src
INCLUDES_DIRS := headers $(BOOST_INCLUDE)
LIBRARY_DIRS := $(BOOST_LIBRARY)

CC := g++
CFLAGS := -std=gnu++20 -Wall -Wextra -Werror -Wpedantic -g3
INCLUDE_FLAGS := $(INCLUDES_DIRS:%=-I %)
LIBRARY_FLAGS := -lboost_program_options $(LIBRARY_DIRS:%=-L %)
TARGET := $(BUILD_DIR)/$(shell basename $(shell pwd))

SOURCES := $(shell find $(SOURCE_DIR) -name '*.cpp')
OBJECTS := $(SOURCES:$(SOURCE_DIR)/%.cpp=$(BUILD_DIR)/%.o)

# Link object files into final executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LIBRARY_FLAGS)

# Compile each .cpp file into a .o file
$(BUILD_DIR)/%.o: $(SOURCE_DIR)/%.cpp
	$(CC) $(CFLAGS) -c $< -o $@ $(INCLUDE_FLAGS)

all: $(TARGET)

run: all
	./$(TARGET)

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all run clean