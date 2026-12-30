ifeq ($(origin CC),default)
CC := $(shell command -v tcc || command -v c99)
endif
CFLAGS = -Wall -Werror -Wwrite-strings -fno-asynchronous-unwind-tables
SDL = $(shell pkg-config --cflags --libs sdl3)

cmill: main.c game.c game.h
	$(CC) $(CFLAGS) -o $@ main.c game.c $(SDL)

.PHONY: clean
clean:
	$(RM) cmill
