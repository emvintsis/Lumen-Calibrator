PREFIX ?= /usr/local
CC     ?= cc
CFLAGS ?= -O2 -g
override CFLAGS += -std=c23 -Wall -Wextra -Wpedantic
SDL_CFLAGS := $(shell pkg-config --cflags sdl3 sdl3-ttf)
SDL_LIBS   := $(shell pkg-config --libs sdl3 sdl3-ttf)

SRC = $(wildcard src/*.c)
HDR = $(wildcard src/*.h)
FONTS = $(wildcard assets/fonts/*.ttf assets/fonts/*.otf)

all: lumen

lumen: $(SRC) $(HDR) $(FONTS)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ $(SRC) $(SDL_LIBS) -lm

TEST_SRC = tests/test_main.c tests/test_calib.c tests/test_edid.c tests/test_i18n.c \
           src/calib.c src/edid.c src/i18n.c src/fonts.c

tests/run: $(TEST_SRC) tests/check.h $(HDR) $(FONTS)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) --coverage -o $@ $(TEST_SRC) $(SDL_LIBS) -lm

test: tests/run
	./tests/run

coverage: clean-coverage test
	@for f in calib edid i18n; do gcov -n tests/run-$$f.gcno | grep -A1 "src/$$f.c'"; done

install: lumen
	install -Dm755 lumen $(DESTDIR)$(PREFIX)/bin/lumen

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/lumen

clean-coverage:
	rm -f *.gcov tests/*.gcda tests/*.gcno

clean: clean-coverage
	rm -f lumen tests/run

# Regenerate the Chinese font subsets after changing the Chinese strings.
fonts:
	python3 tools/subset-cjk.py

.PHONY: all test coverage fonts install uninstall clean clean-coverage
