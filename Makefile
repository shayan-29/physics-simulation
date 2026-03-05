# Target executable
TARGET_EXEC := physics-simulation

# C++ compiler
CXX := /usr/bin/g++

# Directories
DIR := $(shell pwd)
INCLUDE_DIR := ./include
SRC_DIR := ./src
LIB_DIR := ./lib
ASSETS_DIR := ./assets
TEST_DIR := ./test

# C++ compiler flags
# NOTE: The -D flag defines a preprocessor macro, allowing you to access the arguments in your C++ code.
# We hope to read in this macro's argument as a string in the program, so we would need to implement
# Stringizing whenever it's read (see https://gcc.gnu.org/onlinedocs/cpp/Stringizing.html)
CXXFLAGS := -std=c++17 -DDIRECTORY=$(DIR)
LDFLAGS := -lglfw -lvulkan -ldl -lpthread -lX11 -lXrandr -lXi

# Command line args to pass to the final build
CMD_LINE_ARGS := 

# Default build type
BUILD_TYPE := release

# Updating variables based on the passed target
ifeq ($(MAKECMDGOALS),debug)
	BUILD_TYPE := debug
else ifeq ($(MAKECMDGOALS),run)
	BUILD_TYPE := debug
else ifeq ($(MAKECMDGOALS),test)
	BUILD_TYPE := test
	LDFLAGS += -lgtest -lgtest_main -lgmock -lgmock_main
	CMD_LINE_ARGS += test
else ifeq ($(MAKECMDGOALS),clean)
	BUILD_TYPE := 
endif

# Build directories
BIN_DIR := ./bin/$(BUILD_TYPE)
BUILD_DIR := ./build/$(BUILD_TYPE)

# Include directories
INC_DIRS := $(shell find $(INCLUDE_DIR) -type d)
INC_FLAGS := $(addprefix -I,$(INC_DIRS))

# Preprocessor flags
CPPFLAGS := $(INC_FLAGS) -MMD -MP

# C and C++ source files
# Note the single quotes around the * expressions. The shell will incorrectly expand these
# otherwise, but we want to send the * directly to the find command.
SRCS := $(shell find $(SRC_DIR) -name '*.cpp' -or -name '*.c')

# Finding test source files
ifeq ($(BUILD_TYPE),test)
	SRCS += $(shell find $(TEST_DIR) -name '*.cpp' -or -name '*.c')
endif

# Object files and their dependencies
OBJS := $(SRCS:%=$(BUILD_DIR)/%.o)
DEPS := $(OBJS:.o=.d)

# Shaders and spv files
SHADERS := $(shell find $(SRC_DIR) -name '*.vert' -or -name '*.frag' -or -name '*.comp')
SPVS := $(SHADERS:%=$(ASSETS_DIR)/%.spv)

# Dynamic libraries based on the current OS
ifeq ($(shell uname), Darwin)
    LIBS := $(shell find $(LIB_DIR) -name '*.dylib')
else ifeq ($(shell uname), Linux)
    LIBS := $(shell find $(LIB_DIR) -name '*.so')
endif

ifdef LIBS
    # Getting all the directories of LIBS as a space-separated list, replacing the spaces with newlines,
    # sorting the list and only saving unique values, and then placing all the newlines with 
    # '-Wl,-rpath,' (-Wl replaces all proceeding commas with spaces and passes it to the linker.
    # -rpath is for specifying where to find libraries at runtime)
    LDFLAGS += $(shell echo $(dir $(LIBS)) | tr ' ' '\n' | sort -u | sed 's/^/-Wl,-rpath,/')
endif

# Updating compiler flags depending on the build type
ifeq ($(BUILD_TYPE), debug)
    CXXFLAGS += -g -Wall -O0 -DDEBUG
else ifeq ($(BUILD_TYPE), test)
    CXXFLAGS += -g -Wall -O0 -DDEBUG
else
    CXXFLAGS += -O3 -DNDEBUG
endif

# Final build step
$(BIN_DIR)/$(TARGET_EXEC): $(SPVS) $(OBJS)
	mkdir -p $(dir $@)
	$(CXX) $(OBJS) $(LIBS) -o $@ $(LDFLAGS)

# Build step for C source
$(BUILD_DIR)/%.c.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Build step for C++ source
$(BUILD_DIR)/%.cpp.o: %.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

# Build step for shaders
$(ASSETS_DIR)/%.spv: %
	mkdir -p $(dir $@)
	glslc $< -o $@

.PHONY: all release debug test clean run

all release debug: build

run test: build
	$(BIN_DIR)/$(TARGET_EXEC) $(CMD_LINE_ARGS)

build: $(BIN_DIR)/$(TARGET_EXEC)

clean:
	rm -r $(BUILD_DIR) $(BIN_DIR)

# Include the .d makefiles. The - at the front suppresses the errors of missing
# Makefiles. Initially, all the .d files will be missing, and we don't want those
# errors to show up.
-include $(DEPS)