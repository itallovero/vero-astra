CXXFLAGS=-std=c++17 -O2 -I$(GLM) -Wall -Wextra
GLM ?= $(CURDIR)/build/deps/include
GLFW ?= $(CURDIR)/build/deps/glfw-3.4.bin.WIN64
MINGW ?= x86_64-w64-mingw32-g++-posix
SOURCES=third_party/stb_image.h src/main.cpp tests/check.hpp $(wildcard src/*.hpp) src/atlas.inc src/gl.inc
.PHONY: web windows linux
web: build/web/play/city.js
windows: build/windows/VERO-CITY.exe
linux: build/city
src/atlas.inc: tools/font.py tools/OpenSans-Bold.ttf
	python tools/font.py
src/gl.inc: tools/gl.py $(wildcard src/*.hpp)
	python tools/gl.py
build/.assets: tools/assets.py $(wildcard assets/packed/*)
	python tools/assets.py
	touch $@
build/city: $(SOURCES) build/.assets
	mkdir -p build
	$(CXX) $(CXXFLAGS) src/main.cpp -o $@ $(LDFLAGS) -lglfw -l:libGL.so.1
build/web/play/city.js: $(SOURCES) build/.assets
	mkdir -p build/web/play
	em++ $(CXXFLAGS) src/main.cpp -sUSE_GLFW=3 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=67108864 -sSTACK_SIZE=2097152 -sENVIRONMENT=web -o $@
build/windows/VERO-CITY.exe: $(SOURCES) build/.assets
	mkdir -p build/windows
	x86_64-w64-mingw32-windres build/orla.rc -o build/orla.o
	$(MINGW) $(CXXFLAGS) -I$(GLFW)/include src/main.cpp build/orla.o -o $@ -s -static -mwindows -L$(GLFW)/lib-mingw-w64 -lglfw3 -lopengl32 -lgdi32 -lwinmm -ldxgi -lole32 -luuid
