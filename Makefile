PREFIX ?= /usr/local
CC     ?= cc
CFLAGS ?= -O2 -g
override CFLAGS += -std=c11 -Wall -Wextra -Wpedantic
SDL_CFLAGS := $(shell pkg-config --cflags sdl3)
SDL_LIBS   := $(shell pkg-config --libs sdl3)

SRC = src/main.c src/app.c src/patterns.c src/output.c src/hyprland.c src/calib.c
HDR = $(wildcard src/*.h)

all: hdr-calibrate

hdr-calibrate: $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ $(SRC) $(SDL_LIBS) -lm

tests/test_calib: tests/test_calib.c src/calib.c src/calib.h
	$(CC) $(CFLAGS) --coverage -o $@ tests/test_calib.c src/calib.c -lm

test: tests/test_calib
	./tests/test_calib

coverage: clean-coverage test
	gcov -n tests/test_calib-calib.gcno | grep -A1 "src/calib.c"

install: hdr-calibrate
	install -Dm755 hdr-calibrate $(DESTDIR)$(PREFIX)/bin/hdr-calibrate

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/hdr-calibrate

clean-coverage:
	rm -f *.gcov tests/*.gcda tests/*.gcno

clean: clean-coverage
	rm -f hdr-calibrate tests/test_calib

.PHONY: all test coverage install uninstall clean clean-coverage
