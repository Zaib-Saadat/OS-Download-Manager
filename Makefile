QTROOT ?=
ifeq ($(QTROOT),)
FLAGS=$(shell pkg-config --cflags Qt5Widgets)
LIBS=$(shell pkg-config --libs Qt5Widgets)
else
FLAGS=-I$(QTROOT) -I$(QTROOT)/QtCore -I$(QTROOT)/QtWidgets -I$(QTROOT)/QtGui
LIBS=-l:libQt5Widgets.so.5 -l:libQt5Gui.so.5 -l:libQt5Core.so.5
endif
all: build/download-manager
build/download-manager: app/main.cpp $(wildcard app/*.hpp */Module*/*.hpp extra-feature/*.hpp)
	mkdir -p build
	$(CXX) -std=c++17 -fPIC -Wall -Wextra -pthread $(FLAGS) $< -o $@ $(LIBS) -lcurl
test: all
	python3 tests/integration.py
	python3 tests/batch.py
run: all
	./build/download-manager
clean:
	rm -rf build
.PHONY: all test run clean
