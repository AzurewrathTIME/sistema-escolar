CXX = g++
CXXFLAGS = -std=c++17 -Wall -Iinclude
TARGET = servidor

all: $(TARGET)

$(TARGET): src/main.cpp src/Servidor.cpp src/HTTP.cpp src/Usuario.cpp src/BaseDatosTXT.cpp src/Router.cpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) $^

clean:
	rm -f $(TARGET)
