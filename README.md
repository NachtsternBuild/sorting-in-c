# sorting-in-c

Laufzeitvergleich von Selection Sort, Insertion Sort und Quicksort, einmal in C und einmal in Rust.

Beide Programme geben zuerst Kontrolldrucke für N = 20 aus. Danach messen sie für
N = 100, 1000, 10000, 20000 und 50000 den Mittelwert aus je 50 Datensätzen.
Die vollständige Messung braucht deshalb etwas Zeit.

## Benötigte Werkzeuge

| Werkzeug           | C-Version | Rust-Version    | Wozu                    |
|--------------------|-----------|-----------------|-------------------------|
| GNU Make           | ja        | ja              | Bauen und Starten       |
| C-Compiler         | ja        | Linux und macOS | Übersetzen bzw. Linken  |
| Rust (ab 1.88)     | nein      | ja              | `cargo` und `rustc`     |
| Gnuplot            | optional  | optional        | nur für das Diagramm    |

Die Rust-Crates (`rand`, `gnuplot`) lädt `cargo` beim ersten Bauen selbst, dafür ist einmalig eine Internetverbindung nötig.

## Installation

### Linux

C-Compiler, Make, Gnuplot und `curl`:

```bash
# Debian/Ubuntu
sudo apt install build-essential gnuplot curl

# Fedora
sudo dnf group install 'Development Tools'
sudo dnf install gnuplot curl

# Arch Linux
sudo pacman -S --needed base-devel gnuplot curl

# openSUSE
sudo zypper install -t pattern devel_basis
sudo zypper install gnuplot curl

# Alpine
sudo apk add build-base gnuplot curl
```

Rust am besten über [rustup](https://rustup.rs) installieren, weil die Pakete mancher Distributionen älter als 1.88 sind:

```bash
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
```

Danach ein neues Terminal öffnen.

### macOS

Benötigt [Homebrew](https://brew.sh).

```bash
xcode-select --install   # C-Compiler und Make
brew install gnuplot rust
```

### Windows

Gebaut wird in [MSYS2](https://www.msys2.org). Installation in PowerShell:

```powershell
winget install MSYS2.MSYS2
```

Danach im Startmenü **MSYS2 UCRT64** öffnen und dort alles installieren:

```bash
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-rust mingw-w64-ucrt-x86_64-gnuplot
```

Alle `make`-Befehle ebenfalls in diesem Terminal ausführen.

## Verwendung des Makefiles

Alle Befehle im Hauptordner des Projekts ausführen. Mit `IMPL` wird die Variante gewählt: `c` (Vorgabe) oder `rust`.

| Befehl       | Wirkung                                                  |
|--------------|----------------------------------------------------------|
| `make`       | Werkzeuge prüfen und bauen                               |
| `make run`   | bauen und Messung starten                                |
| `make plot`  | wie `run`, zusätzlich PNG-Diagramm (braucht Gnuplot)     |
| `make check` | Compiler und Gnuplot prüfen, ohne zu bauen               |
| `make clean` | Programme und Ergebnisdateien **beider** Varianten löschen |
| `make help`  | Kurzhilfe anzeigen                                       |

Beispiele:

```bash
make run              # C-Version
make run IMPL=rust    # Rust-Version
make plot IMPL=rust   # Rust-Version mit Diagramm
make -B run CC=clang  # C-Version mit anderem Compiler (-B erzwingt den Neubau)
```

### Ohne Makefile

```bash
cc -O2 -Wall -Wextra -std=c11 sorting.c -o sorting
./sorting --plot
```

```bash
cd sorting-rs
cargo run --release -- --plot   # ohne --release sind die Zeiten nicht aussagekräftig
cargo test
```

Beide Programme kennen die Optionen `--plot` und `--help`.

## Projektstruktur

```text
.
├── Makefile          Bauen, Starten und Abhängigkeitsprüfung
├── sorting.c         C-Version
├── sorting-rs/       Rust-Version
│   ├── Cargo.toml    Paketdaten, Abhängigkeiten, minimale Rust-Version
│   ├── Cargo.lock    festgeschriebene Crate-Versionen
│   └── src/main.rs   Programm und Test
├── LICENSE           GNU GPL v3
└── README.md
```

Beide Versionen sind gleich aufgebaut: Datensatz erzeugen (zufällige Permutation von 0 bis N-1),
die drei Sortierverfahren, Kontrolldrucke, Zeitmessung und Diagramm.

### Ergebnisdateien

| Datei             | C-Version    | Rust-Version  | Inhalt                  |
|-------------------|--------------|---------------|-------------------------|
| `sorting.csv`     | Hauptordner  | `sorting-rs/` | Messwerte in Sekunden   |
| `sorting.png`     | Hauptordner  | `sorting-rs/` | Diagramm (mit `--plot`) |
| `sorting.gnuplot` | Hauptordner  | entfällt      | Skript für Gnuplot      |

Wird ein Programm direkt gestartet, landen die Dateien im aktuellen Ordner.
