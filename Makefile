CXX = g++
CXXFLAGS = -std=c++20 -O2 -Wall
TARGET = cache_sim
SRCS = main.cpp
HEADERS = Node.h DoublyLinkedList.h CacheBase.h Compare_SimpleLRU.h Compare_FIFOCache.h LRUCache.h SLRUCache.h

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET) *.exe