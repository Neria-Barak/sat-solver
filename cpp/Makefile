# Compiler
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Iinclude -O3

# Directories
SRC_DIR = .
OBJ_DIR = obj
BIN_DIR = bin

# Find all .cpp files in src/
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
# Replace .cpp with .o and put them in obj/
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

# Output binary name
TARGET = $(BIN_DIR)/main

# Default rule
all: $(TARGET)

# Link object files into the final executable
$(TARGET): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(OBJS) -o $(TARGET)

# Compile .cpp to .o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean up build files
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

# Run the program
run: all
	./$(TARGET)
