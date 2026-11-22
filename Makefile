CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2

rescue: $(wildcard src/*.cpp src/*.h)
	$(CXX) $(CXXFLAGS) src/*.cpp -o rescue

clean:
	rm -f rescue rescue.exe
