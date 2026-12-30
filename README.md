# Polym

**Polym** is a lightweight, cross-platform, sample-accurate 4-track vocal polymetronome written in C using **GTK3**, **Cairo**, **miniaudio**, and **espeak-ng**.

Designed for musicians, drummers, and percussionists practicing complex polyrhythms and odd time signatures, it combines a 64-bit integer sample-accurate audio engine with interactive polygonal/linear visualizations and bilingual voice counting (Italian & English).

---

## Download & Quick Start

Pre-built installers and binaries for **Linux**, **Windows**, **macOS**, and **Raspberry Pi** are available on the [Releases](https://github.com/ptagliav/poly-metronomo/releases) page.

* **Linux / Raspberry Pi (`.deb` installer — Recommended):** Download `polym-linux-amd64.deb` (x86_64 PC) or `polym-raspberry-pi-arm64.deb` (Raspberry Pi) and install it with:
  ```bash
  sudo apt install ./polym-*.deb
  ```
  This automatically installs all required dependencies (`GTK3`, `espeak-ng`) and adds **Polym** to your Applications menu.
* **Linux / Raspberry Pi (Standalone binary):** Alternatively, download `polym-linux-x86_64` or `polym-raspberry-pi-arm64`, make it executable, and run it:
  ```bash
  chmod +x polym-*
  ./polym-*
  ```
* **Windows:** Download `polym-windows-x86_64.zip`, extract the archive, and double-click `polym.exe` to run.
* **macOS:** Download `polym-macos`, make it executable (`chmod +x polym-macos`), and run it (requires `gtk+3` and `espeak-ng` installed via Homebrew).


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

## Build from Source

### 🐧 Linux (Debian / Ubuntu / Raspberry Pi OS)

1. **Install dependencies:**
   ```bash
   sudo apt update
   sudo apt install build-essential pkg-config libgtk-3-dev libespeak-ng-dev espeak-ng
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
![Polym Screenshot](screenshot.png)
---

## License

This project is open-source software released under the **MIT License**.

## Credits & Acknowledgments

- **Author:** Paolo Tagliavini ([ptagliav](https://github.com/ptagliav))
- **Audio Engine:** [miniaudio](https://miniaud.io) by David Reid — single-file cross-platform audio playback library.
- **Speech Synthesis:** [eSpeak NG](https://github.com/espeak-ng) (Desktop) & Android `TextToSpeech` API (Android).
- **GUI & Graphics:** [GTK 3](https://gtk.org) & [Cairo](https://cairographics.org) (Desktop), Android Canvas & NDK/JNI (Android).

