CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude -Ilibs -Ilibs/imgui $(shell pkg-config --cflags sdl2 SDL2_image 2>/dev/null || echo "-I/usr/include/SDL2")
LDFLAGS = $(shell pkg-config --libs sdl2 SDL2_image 2>/dev/null || echo "-lSDL2 -lSDL2_image")

ifneq ($(OS),Windows_NT)
LDFLAGS += -ldl
endif

TARGET = bin/kamus_app
TEST_TARGET = bin/test_hashmap
TEST_SDL_CFLAGS = $(shell pkg-config --cflags sdl2 2>/dev/null || echo "-Itests/stubs")
TEST_CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -Ilibs -Ilibs/imgui $(TEST_SDL_CFLAGS)
SRC_DIRS = src libs/imgui

SRCS = src/main.cpp \
       libs/imgui/imgui.cpp \
       libs/imgui/imgui_draw.cpp \
       libs/imgui/imgui_tables.cpp \
       libs/imgui/imgui_widgets.cpp \
       libs/imgui/imgui_impl_sdl2.cpp \
       libs/imgui/imgui_impl_sdlrenderer2.cpp

OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "=========================================================="
	@echo "Build Sukses! Jalankan aplikasi dengan: ./bin/kamus_app"
	@echo "atau ketik: make run"
	@echo "=========================================================="

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	@./$(TARGET)

test:
	@mkdir -p bin
	$(CXX) $(TEST_CXXFLAGS) tests/test_hashmap.cpp -o $(TEST_TARGET)
	@./$(TEST_TARGET)

test-asan:
	@mkdir -p bin
	$(CXX) $(TEST_CXXFLAGS) -fsanitize=address,undefined tests/test_hashmap.cpp -o $(TEST_TARGET)_asan
	@./$(TEST_TARGET)_asan

test-valgrind:
	@mkdir -p bin
	$(CXX) $(TEST_CXXFLAGS) tests/test_hashmap.cpp -o $(TEST_TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./$(TEST_TARGET)

clean:
	rm -rf bin $(OBJS)

.PHONY: all run test test-asan test-valgrind clean
