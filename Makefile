CXX=g++
CXXFLAGS=-std=c++17 -Wall -pthread -Iinclude -Ietl

all:
	$(CXX) $(CXXFLAGS) src/threadpool.cpp tests/test_scheduler.cpp -o scheduler

run:
	./scheduler

clean:
	rm -f scheduler