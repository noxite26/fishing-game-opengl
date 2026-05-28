CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall
LDFLAGS = -framework OpenGL -framework GLUT -Wno-deprecated-declarations

TARGET = fishing_adventure
SRC = fishing_adventure.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(SRC) -o $(TARGET) $(CXXFLAGS) $(LDFLAGS)

clean:
	rm -f $(TARGET)
