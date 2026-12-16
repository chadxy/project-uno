CXXFLAGS ?= -O2
FLAGS = -std=c++17 -Ibuild $(CXXFLAGS)
STATIC = -static-libgcc -static-libstdc++ -s
LINUX_LIBS = $(shell fltk-config --ldstaticflags) -lXext -pthread -ldl
MINGW = x86_64-w64-mingw32
FLTK = build/fltk-1.3.11
SOURCES = main.cpp desktop.h art.h build/stb_image.h

.PHONY: linux windows test
linux: build/drift
windows: build/Drift.exe

build/stb_image.h:
	mkdir -p build
	curl -fsSL https://raw.githubusercontent.com/nothings/stb/21866938dc8288aec83f31bb02e655a0d3847cd7/stb_image.h -o $@.tmp
	echo "dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020  $@.tmp" | sha256sum -c -
	mv $@.tmp $@

build/drift: $(SOURCES)
	$(CXX) $(FLAGS) $(STATIC) $< $(LINUX_LIBS) -o $@

build/tests: tests.cpp $(SOURCES)
	$(CXX) $(FLAGS) $< $(LINUX_LIBS) -o $@

test: build/tests
	build/tests

$(FLTK)/lib/libfltk.a:
	mkdir -p build
	curl -fsSL https://deb.debian.org/debian/pool/main/f/fltk1.3/fltk1.3_1.3.11.orig.tar.gz -o build/fltk.tar.gz
	echo "92805abc84505e3e7e27aec775ab0754ecb4182fe2d8ff2a9d568ccdcb2811ac  build/fltk.tar.gz" | sha256sum -c -
	tar -C build -xzf build/fltk.tar.gz
	cd $(FLTK) && ./configure --host=$(MINGW) --disable-gl --disable-shared --disable-threads --disable-largefile --disable-xft
	$(MAKE) -C $(FLTK)/src ../lib/libfltk.a

build/Drift.exe: $(SOURCES) $(FLTK)/lib/libfltk.a
	$(MINGW)-g++ $(FLAGS) -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -DWIN32 -static $(STATIC) -I$(FLTK) main.cpp $(FLTK)/lib/libfltk.a -lole32 -luuid -lcomctl32 -lgdi32 -lcomdlg32 -lshell32 -lws2_32 -mwindows -o $@
