CXX ?= g++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra

TARGET := compiler
SOURCES := SysY_Optimizing_RISCV_Compiler.cpp

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) -o $@ $(SOURCES)

clean:
	rm -f $(TARGET)
