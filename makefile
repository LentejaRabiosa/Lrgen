CXX = clang++
CXXFLAGS = -std=c++20 -O2 -Wall

SRC = main.cpp
OBJ = $(patsubst %.cpp,build/%.o,$(SRC))
TARGET = target/Lrgen

all: $(TARGET)

run: all
	./$(TARGET)

$(TARGET): $(OBJ)
	mkdir -p target
	$(CXX) $(CXXFLAGS) -o $@ $^

build/%.o: %.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Crear carpeta build si no existe
build:
	mkdir -p build

clean:
	rm -rf build
