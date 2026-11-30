CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17

simulador: simulador.cpp
	$(CXX) $(CXXFLAGS) -o simulador simulador.cpp -lpthread

clean:
	rm -f simulador
