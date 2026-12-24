# Polym

**Polym** is a lightweight, cross-platform, sample-accurate 4-track vocal polymetronome written in C using **GTK3**, **Cairo**, **miniaudio**, and **espeak-ng**.

Designed for musicians, drummers, and percussionists practicing complex polyrhythms and odd time signatures, it combines a 64-bit integer sample-accurate audio engine with interactive polygonal/linear visualizations and bilingual voice counting (Italian & English).

---
## Download e Installazione

Puoi scaricare gli eseguibili precompilati per **Linux**, **Windows**, **macOS** e **Raspberry Pi (ARM64)** direttamente dalla pagina delle [Releases](https://github.com).

### Avvio rapido
* **Windows:** scarica `polym-windows-x86_64.exe` e avvialo con doppio clic.
* **Linux / Raspberry Pi:** scarica il file corrispondente (`polym-linux-x86_64` o `polym-raspberry-pi-arm64`), rendilo eseguibile e avvialo da terminale:
  ```bash
  chmod +x polym-*
  ./polym-*
  ```
  *(Assicurati di avere installato `libgtk-3-0` ed `espeak-ng` sul sistema).*
* **macOS:** scarica `polym-macos`, rendilo eseguibile da terminale con `chmod +x polym-macos` e avvialo (richiede `gtk+3` ed `espeak-ng` installati via Homebrew).

---
## Features

* **Cross-Platform Audio Engine (`miniaudio`):** Uses a 64-bit integer master cycle clock (`44.1 kHz`) for zero drift and sub-millisecond synchronization across **Linux** (PulseAudio/ALSA/JACK), **Windows** (WASAPI/DirectSound/WinMM), and **macOS** (CoreAudio).
* **8 Synthesized Percussion Sounds:** Real-time DSP synthesis with independent sound selection and volume sliders per track:
  * *Beep (Sine)*, *Woodblock*, *Cowbell*, *Hi-Hat / Click*, *Clave*, *Rimshot*, *Tom / Bongo*, *Maraca / Shaker*.
* **5-Level Beat Dynamics:** Click directly on any beat node in the visualizer to cycle through:
  1. `Ghost` (soft/low)
  2. `Normal`
  3. `Accent`
  4. `Strong` (*sforzando*)
  5. `Mute`
* **Bilingual Voice & UI (IT / EN):** Built-in vocal counting (`1..16`) with optional eighth-note subdivisions (`"e"` / `"and"`), selectable Male/Female timbre, and dedicated volume slider. Switching language updates both the voice synthesizer and the entire graphical interface on the fly.
* **Dual Visualization Modes:** Switch seamlessly between **Circular Polygon View** (concentric rings, geometric polyrhythm polygons, and rotating sweep hand) and **Linear Grid View**.
* **Speed Trainer (Training Mode):** Automatically increments BPM by a configurable step every *N* cycles until reaching a target tempo.
* **Tap Tempo & Persistent Setup:** Built-in Tap Tempo detector and automatic saving/restoring of all settings in the user configuration directory (`~/.config/polymetronome/config.ini` on Linux/macOS or `%LOCALAPPDATA%\polymetronome\config.ini` on Windows).

---

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| **`Space`** | Start / Stop the metronome |
| **`T`** | Tap Tempo |
| **`Up` / `Down`** (or **`+` / `-`**) | Increase / Decrease tempo by `1 BPM` (hold **`Shift`** for `±5 BPM`) |
| **`1` – `4`** | Toggle Tracks 1 to 4 on / off |
| **`V`** | Toggle guide Voice on / off |
| **`C`** | Switch between Circular View and Linear View |
| **`I`** | Show / Hide the Settings panel |
| **`Esc`** | Unfocus numeric input fields |

---

## Prerequisites

Before compiling, download the single-header [miniaudio.h](https://githubusercontent.com/mackron/miniaudio/master/miniaudio.h) library into the root folder of the project:

```bash
wget -O miniaudio.h https://githubusercontent.com/mackron/miniaudio/master/miniaudio.h
```

---

## Build & Installation

### 🐧 Linux (Debian / Ubuntu / Raspberry Pi OS)

1. **Install dependencies:**
   ```bash
   sudo apt update
   sudo apt install build-essential pkg-config libgtk-3-dev espeak-ng
   ```

2. **Compile and install locally** (installs binary to `~/.local/bin/polym`, icon, and desktop entry):
   ```bash
   make
   make install
   ```
   *(Make sure `~/.local/bin` is included in your `$PATH` environment variable).*

---

### 🪟 Windows (MSYS2 UCRT64)

1. Open the **MSYS2 UCRT64** terminal and install the toolchain, GTK3, and `espeak-ng`:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-gtk3 mingw-w64-ucrt-x86_64-espeak-ng make
   ```

2. **Compile:**
   ```bash
   make
   ```
   This builds a native `polym.exe` GUI executable (without a background console window).

---

### 🍎 macOS (Homebrew)

1. **Install dependencies:**
   ```bash
   brew install gtk+3 pkg-config espeak-ng
   ```

2. **Compile:**
   ```bash
   make
   ```
   Run the application with `./polym`.

---

## Clean & Uninstall

* **Remove compiled objects and binaries:**
  ```bash
  make clean
  ```
* **Uninstall local Linux installation:**
  ```bash
  make uninstall
  ```

---

## License

This project is open-source software released under the **MIT License**.

