# Makefile for the geometric verification program (assignment 2)
#   make        -> optimized program "verify" (for experiments)
#   make debug  -> program "verify_debug" with debug info, no optimization (for gdb / VS Code)
#   make update_cache -> one-off program that adds the keypoint positions to the SIFT cache

CXX         = g++
COMMONFLAGS = -std=c++17 -Wall -Wextra $(shell pkg-config --cflags opencv4)
CXXFLAGS    = $(COMMONFLAGS) -O2
DEBUGFLAGS  = $(COMMONFLAGS) -O0 -g
LDLIBS      = $(shell pkg-config --libs opencv4)

SRC_DIR       = src
OBJ_DIR       = obj
DEBUG_OBJ_DIR = obj_debug
TARGET        = verify
DEBUG_TARGET  = verify_debug

UPDATE_TARGET = update_cache

# UpdateCache.cpp is the main() of update_cache, not part of the main program
UPDATE_MAIN   = $(SRC_DIR)/UpdateCache.cpp
SOURCES       = $(filter-out $(UPDATE_MAIN),$(wildcard $(SRC_DIR)/*.cpp))
UPDATE_OBJECTS = $(OBJ_DIR)/UpdateCache.o $(OBJ_DIR)/DescriptorSet.o $(OBJ_DIR)/SiftExtractor.o \
                 $(OBJ_DIR)/FileUtils.o $(OBJ_DIR)/Split.o
OBJECTS       = $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SOURCES))
DEBUG_OBJECTS = $(patsubst $(SRC_DIR)/%.cpp,$(DEBUG_OBJ_DIR)/%.o,$(SOURCES))

all: $(TARGET)

debug: $(DEBUG_TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDLIBS)

$(DEBUG_TARGET): $(DEBUG_OBJECTS)
	$(CXX) $(DEBUGFLAGS) -o $@ $^ $(LDLIBS)

$(UPDATE_TARGET): $(UPDATE_OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDLIBS)

# -MMD -MP: also create .d files so a change in a header rebuilds the .cpp files that use it
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(DEBUG_OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(DEBUG_OBJ_DIR)
	$(CXX) $(DEBUGFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(DEBUG_OBJ_DIR) $(TARGET) $(DEBUG_TARGET) $(UPDATE_TARGET)

-include $(OBJECTS:.o=.d) $(DEBUG_OBJECTS:.o=.d) $(OBJ_DIR)/UpdateCache.d

.PHONY: all debug clean
