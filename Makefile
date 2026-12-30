CC = gcc
CFLAGS = -O2 -Wall -Wextra
PKG_CFLAGS = $(shell pkg-config --cflags gtk+-3.0)
PKG_LIBS = $(shell pkg-config --libs gtk+-3.0)

SRC = main.c ui.c visualizer.c audio.c voice.c config.c
OBJ = $(SRC:.c=.o)

UNAME_S := $(shell uname -s)

ifeq ($(OS),Windows_NT)
    TARGET = polym.exe
    LDFLAGS = -mwindows -lespeak-ng -lm -lpthread
else ifeq ($(UNAME_S),Darwin)
    TARGET = polym
    HOMEBREW_PREFIX := $(shell brew --prefix 2>/dev/null || echo /opt/homebrew)
    CFLAGS += -I$(HOMEBREW_PREFIX)/include
    LDFLAGS = -L$(HOMEBREW_PREFIX)/lib -lespeak-ng -framework CoreAudio -framework AudioToolbox -framework CoreFoundation -lm -lpthread
else
    TARGET = polym
    LDFLAGS = -lespeak-ng -lm -lpthread -ldl
endif

PREFIX = $(HOME)/.local
BINDIR = $(PREFIX)/bin
ICONDIR = $(PREFIX)/share/icons/hicolor/256x256/apps
APPDIR = $(PREFIX)/share/applications

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(PKG_LIBS) $(LDFLAGS)

%.o: %.c app.h miniaudio.h
	$(CC) $(CFLAGS) $(PKG_CFLAGS) -c $< -o $@

install: $(TARGET)
	install -d $(BINDIR) $(ICONDIR) $(APPDIR)
	install -m 755 $(TARGET) $(BINDIR)/$(TARGET)
	install -m 644 polym.png $(ICONDIR)/polym.png
	install -m 644 polym.desktop $(APPDIR)/polym.desktop
	-gtk-update-icon-cache -f -t $(PREFIX)/share/icons/hicolor 2>/dev/null || true
	-update-desktop-database $(APPDIR) 2>/dev/null || true

uninstall:
	rm -f $(BINDIR)/$(TARGET) $(ICONDIR)/polym.png $(APPDIR)/polym.desktop

clean:
	rm -f $(OBJ) $(TARGET) polym.exe

.PHONY: all install uninstall clean

