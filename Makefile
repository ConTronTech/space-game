CXX      := g++
CXXFLAGS := -std=c++17 -Wall -O2 -Iinclude $(shell pkg-config --cflags sdl2 SDL2_ttf)
LDFLAGS  := $(shell pkg-config --libs sdl2 SDL2_ttf) -lSDL2_mixer -lSDL2_image -lGL -lGLU -lm

TARGET   := space-game
SRCS     := $(shell find src -name '*.cpp')
OBJS     := $(SRCS:.cpp=.o)
HEADERS  := $(shell find include -name '*.h')

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	find src -name '*.o' -delete
	rm -f $(TARGET)

.PHONY: all clean
