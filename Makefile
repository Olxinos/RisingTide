CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic -O3
SRC      := main.cpp
EXECUTABLE := a.out

all: $(EXECUTABLE)

$(EXECUTABLE): $(SRC)
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm $(EXECUTABLE)

.PHONY: all clean