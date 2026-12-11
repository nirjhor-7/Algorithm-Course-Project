CXX      := g++
CXXFLAGS := -std=c++11 -O2 -Wall -Wextra
TARGET   := emergency_queue

all: $(TARGET)

$(TARGET): main.cpp patient.hpp heap.hpp escalate.hpp aging.hpp sim_bench.hpp storage_stats.hpp ui.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o $(TARGET)

test: $(TARGET)
	./$(TARGET) --test

bench: $(TARGET)
	./$(TARGET) --bench

debug: main.cpp
	$(CXX) -std=c++11 -g -fsanitize=address,undefined -Wall -Wextra main.cpp -o $(TARGET)_debug
	./$(TARGET)_debug --test

clean:
	rm -f $(TARGET) $(TARGET)_debug patients_data.txt
