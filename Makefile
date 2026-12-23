# Makefile fuer Linux, macOS und Windows (mit GNU Make + MinGW-w64/MSYS2)
#
# Standard:
#   make
#   make check
#   make plot
#
# Compiler kann bei Bedarf überschrieben werden:
#   make CC=clang
#   make CC=x86_64-w64-mingw32-gcc

# Variablen; ?= lässt Vorgaben aus der Umgebung bestehen
APP       := sorting
SOURCE    := sorting.c
CC       ?= cc
CFLAGS   ?= -O2 -Wall -Wextra -std=c11
LDFLAGS  ?=
GNUPLOT  ?= gnuplot

# Unter Windows bekommt das Programm die Endung .exe
ifeq ($(OS),Windows_NT)
    EXE := .exe
else
    EXE :=
endif

TARGET := $(APP)$(EXE)

.PHONY: all build check check-compiler check-gnuplot plot clean help

all: build

# Erst Compiler prüfen, dann nur bei geändertem Quelltext neu bauen
build: check-compiler $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $@ $(LDFLAGS)

# Prüft alle Werkzeuge, ohne etwas zu bauen
check: check-compiler check-gnuplot
	@echo ""
	@echo Pruefung abgeschlossen.

check-compiler:
	@echo Pruefe C-Compiler "$(CC)" ...
	@command -v "$(firstword $(CC))" >/dev/null 2>&1 || { \
		echo "FEHLER: C-Compiler '$(firstword $(CC))' wurde nicht gefunden."; \
		echo "Installationshinweise:"; \
		echo "  Debian/Ubuntu: sudo apt install build-essential"; \
		echo "  Fedora:        sudo dnf group install 'Development Tools'"; \
		echo "  Arch Linux:    sudo pacman -S --needed base-devel"; \
		echo "  openSUSE:      sudo zypper install -t pattern devel_basis"; \
		echo "  Alpine:        sudo apk add build-base"; \
		echo "  macOS:         xcode-select --install (oder: brew install gcc)"; \
		echo "  Windows:       MSYS2 installieren, dann im UCRT64-Terminal: pacman -S --needed mingw-w64-ucrt-x86_64-gcc make"; \
		exit 1; \
	}
	@echo "C-Compiler gefunden."

check-gnuplot:
	@echo "Pruefe Gnuplot ..."
	@command -v "$(GNUPLOT)" >/dev/null 2>&1 || { \
		echo "HINWEIS: Gnuplot ist nicht installiert oder nicht im PATH."; \
		echo "Das Programm kann trotzdem gebaut und ohne --plot ausgeführt werden."; \
		echo "Installationshinweise:"; \
		echo "  Debian/Ubuntu: sudo apt install gnuplot"; \
		echo "  Fedora:        sudo dnf install gnuplot"; \
		echo "  Arch Linux:    sudo pacman -S gnuplot"; \
		echo "  openSUSE:      sudo zypper install gnuplot"; \
		echo "  Alpine:        sudo apk add gnuplot"; \
		echo "  macOS:         brew install gnuplot"; \
		echo "  Windows:       winget install gnuplot.gnuplot (oder Gnuplot-Installer verwenden)"; \
		exit 1; \
	}
	@echo "Gnuplot gefunden."

# Bauen, messen und Diagramm erzeugen
plot: build check-gnuplot
	./$(TARGET) --plot

# Entfernt das Programm und alle erzeugten Dateien
clean:
	$(RM) $(TARGET) sorting.csv sorting.gnuplot sorting.png

help:
	@echo "Verfügbare Ziele:"
	@echo "  make          Programm kompilieren"
	@echo "  make check    Compiler und Gnuplot pruefen"
	@echo "  make plot     Kompilieren, Messung starten und PNG-Diagramm erzeugen"
	@echo "  make clean    Programm und erzeugte Ergebnisdateien entfernen"
	@echo ""
	@echo "Hinweis: Gnuplot wird nur für die Diagrammerstellung benoetigt."
