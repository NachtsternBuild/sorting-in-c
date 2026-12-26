# Makefile fuer Linux, macOS und Windows (mit GNU Make + MinGW-w64/MSYS2)
#
# Standard:
#   make
#   make check
#   make plot
#
# Variante wählen (c ist Vorgabe):
#   make run IMPL=c
#   make run IMPL=rust
#   make plot IMPL=rust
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
CARGO    ?= cargo
RUSTC    ?= rustc
IMPL     ?= c
RUST_DIR := sorting-rs

ifeq ($(filter $(IMPL),c rust),)
    $(error Unbekannte Variante IMPL=$(IMPL), erlaubt sind c und rust)
endif

# Unter Windows bekommt das Programm die Endung .exe
ifeq ($(OS),Windows_NT)
    EXE := .exe
else
    EXE :=
endif

TARGET := $(APP)$(EXE)

.PHONY: all build run check check-c check-rust check-gnuplot plot clean help

all: build

# Erst Werkzeuge prüfen, dann bauen. Ob neu gebaut werden muss, entscheidet
# bei C make und bei Rust cargo (cargo lädt auch fehlende Crates).
ifeq ($(IMPL),rust)
build: check-rust
	cd $(RUST_DIR) && $(CARGO) build --release
else
build: check-c $(TARGET)
endif

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $@ $(LDFLAGS)

# Prüft alle Werkzeuge, ohne etwas zu bauen
check: check-$(IMPL) check-gnuplot
	@echo ""
	@echo Pruefung abgeschlossen.

check-c:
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

# Die nötige Rust-Version steht in Cargo.toml, cargo prüft sie selbst.
# Zum Linken braucht Rust unter Linux und macOS zusätzlich den C-Compiler.
check-rust: $(if $(EXE),,check-c)
	@echo "Pruefe Rust-Toolchain ..."
	@for tool in "$(CARGO)" "$(RUSTC)"; do \
		command -v "$$tool" >/dev/null 2>&1 || { \
			echo "FEHLER: '$$tool' wurde nicht gefunden."; \
			echo "Installationshinweis: https://rustup.rs"; \
			exit 1; \
		}; \
	done
	@echo "Rust-Toolchain gefunden."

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

# Bauen und messen. Die Ergebnisdateien der Rust-Version liegen in sorting-rs/.
ifeq ($(IMPL),rust)
RUN := cd $(RUST_DIR) && $(CARGO) run --release --
else
RUN := ./$(TARGET)
endif

run: build
	$(RUN)

# Bauen, messen und Diagramm erzeugen
plot: check-gnuplot build
	$(RUN) --plot

# Entfernt beide Programme und alle erzeugten Dateien
clean:
	$(RM) $(TARGET) sorting.csv sorting.gnuplot sorting.png
	$(RM) $(RUST_DIR)/sorting.csv $(RUST_DIR)/sorting.png
	@if command -v "$(CARGO)" >/dev/null 2>&1; then cd $(RUST_DIR) && $(CARGO) clean -p sorting-rs && $(CARGO) clean -p sorting-rs --release; fi

help:
	@echo "Verfügbare Ziele:"
	@echo "  make          Programm kompilieren"
	@echo "  make run      Kompilieren und Messung starten"
	@echo "  make plot     Wie run, zusätzlich PNG-Diagramm erzeugen"
	@echo "  make check    Compiler und Gnuplot pruefen"
	@echo "  make clean    Programme und erzeugte Ergebnisdateien entfernen"
	@echo ""
	@echo "Variante: IMPL=c (Vorgabe) oder IMPL=rust, z. B. make run IMPL=rust"
	@echo "Hinweis: Gnuplot wird nur für die Diagrammerstellung benoetigt."
