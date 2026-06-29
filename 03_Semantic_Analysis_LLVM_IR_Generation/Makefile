CXX ?= g++
CXXFLAGS ?= -O2 -std=c++11 -Wall -Wextra

TARGET := compiler
SOURCES := SysY_LLVM_IR_Compiler.cpp

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) -o $@ $(SOURCES)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) output.ll testfile.txt actual*.txt diff*.txt
