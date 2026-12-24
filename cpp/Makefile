CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET = laba2
SOURCES = main.cpp stack.cpp set.cpp slist.cpp partition.cpp array.cpp tree.cpp hash_table.cpp lru_cache.cpp

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
