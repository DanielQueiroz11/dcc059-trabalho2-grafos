CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
INCLUDES  = -Iinclude

SRC = src/main.cpp src/Grafo.cpp src/Solucao.cpp src/Verificador.cpp src/Algoritmos.cpp
OBJ = $(SRC:src/%.cpp=build/%.o)

all: mlst exato

mlst: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

build:
	mkdir -p build

exato: ferramentas/exato.cpp build/Grafo.o build/Verificador.o build/Solucao.o
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $^

clean:
	rm -rf build mlst exato

.PHONY: all clean
