# Compiler and flags
CXX      := g++
CXXFLAGS := -std=c++23 -Wall -Wextra -O2

# Directories
SRC_DIR  := src
BIN_DIR  := bin
OBJ_DIR  := $(BIN_DIR)/obj

# Target executable
TARGET   := $(BIN_DIR)/ComPLEX

# Automatically find all .cpp files in src/ and its subdirectories
SRCS     := $(shell find $(SRC_DIR) -name '*.cpp')

# Map .cpp files to .o and .d (dependency) files in bin/obj/
OBJS     := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))
DEPS     := $(OBJS:.o=.d)

# Include flags (allows #include "header.h" relative to src/ or subfolders)
INC_DIRS := $(shell find $(SRC_DIR) -type d)
INC_FLAGS:= $(addprefix -I, $(INC_DIRS))

# Default rule
all: $(TARGET)

# Link object files into the final binary
$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJS) -o $@

# Compile .cpp to .o and generate .d header dependency files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INC_FLAGS) -MMD -MP -c $< -o $@

# Include generated header dependencies
-include $(DEPS)

# Clean build artifacts
clean:
	rm -rf $(BIN_DIR)/

# Run the server
run:
	./$(TARGET)

# Phony targets
.PHONY: all clean run
