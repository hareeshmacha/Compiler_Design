# Phase 4 - end-to-end compiler: C-like source -> three-address code -> MIPS (MARS 4.5)
#
#   make            builds ./compiler (bison + flex + g++)
#   make clean      removes the build files and test outputs
#
# Usage: ./compiler <source.c> [output_dir]   ->  output_dir/<source>.asm and .ir
CXX = g++
CXXFLAGS = -Wall -std=c++17 -Iinclude -Iobj

SRC_DIR = src
OBJ_DIR = obj

SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

TARGET = compiler

all: $(TARGET)

# Bison generates the parser and its token header, flex the scanner.
# Without bison / flex installed, the copies in src/generated/ (made from the
# same parser.y and lexer.l) are used instead.
HAVE_BISON := $(shell command -v bison 2> /dev/null)
HAVE_FLEX  := $(shell command -v flex 2> /dev/null)

ifneq ($(HAVE_BISON),)
$(OBJ_DIR)/parser.tab.cpp $(OBJ_DIR)/parser.tab.hpp: $(SRC_DIR)/parser.y | $(OBJ_DIR)
	bison -d -Wno-conflicts-sr -o $(OBJ_DIR)/parser.tab.cpp $(SRC_DIR)/parser.y
else
$(OBJ_DIR)/parser.tab.cpp $(OBJ_DIR)/parser.tab.hpp: | $(OBJ_DIR)
	cp $(SRC_DIR)/generated/parser.tab.cpp $(SRC_DIR)/generated/parser.tab.hpp $(OBJ_DIR)/
endif

ifneq ($(HAVE_FLEX),)
$(OBJ_DIR)/lex.yy.cpp: $(SRC_DIR)/lexer.l $(OBJ_DIR)/parser.tab.hpp
	flex -o $(OBJ_DIR)/lex.yy.cpp $(SRC_DIR)/lexer.l
else
$(OBJ_DIR)/lex.yy.cpp: $(OBJ_DIR)/parser.tab.hpp
	cp $(SRC_DIR)/generated/lex.yy.cpp $(OBJ_DIR)/
endif

$(OBJ_DIR)/parser.tab.o: $(OBJ_DIR)/parser.tab.cpp
	$(CXX) $(CXXFLAGS) -Wno-unused-function -c $< -o $@

$(OBJ_DIR)/lex.yy.o: $(OBJ_DIR)/lex.yy.cpp
	$(CXX) $(CXXFLAGS) -Wno-unused-function -c $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(OBJ_DIR)/parser.tab.hpp $(wildcard include/*.hpp)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(TARGET): $(OBJ_DIR)/parser.tab.o $(OBJ_DIR)/lex.yy.o $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

clean:
	rm -rf $(OBJ_DIR) $(TARGET) $(TARGET).exe output test/output

.PHONY: all clean
