# Subway Runner 3D

An original, small 3D endless-runner game built with **C++**, **OpenGL**, and **FreeGLUT**. It is designed as a Computer Graphics course project and uses procedurally drawn shapes, so no external game assets are required.

> This is a Subway Surfers-inspired student project. It is not affiliated with, endorsed by, or a reproduction of the commercial Subway Surfers game. All visuals are original geometric shapes.

## Features

- Three-lane endless-runner gameplay
- Keyboard and mouse controls
- Jump over barriers
- Slide under overhead obstacles
- Avoid oncoming trains by changing lanes
- Collect spinning coins
- Score, coin counter, and best score for the current run
- Increasing difficulty as the run continues
- Start, pause, game-over, and restart states
- Procedural 3D environment; no external assets needed

## Requirements

- Windows, Linux, or macOS
- A C++11-compatible compiler
- OpenGL and GLU development libraries
- FreeGLUT development headers and libraries

## Build on Windows (MinGW)

Make sure FreeGLUT is installed and that your compiler can find `GL/freeglut.h` and `libfreeglut.a` (or the matching FreeGLUT library).

From the project root, run:

```bash
g++ -std=c++11 -O2 src/main.cpp -o SubwayRunner3D.exe -lfreeglut -lopengl32 -lglu32
```

If Windows cannot find `freeglut.dll` when launching the game, place the matching 64-bit or 32-bit `freeglut.dll` beside `SubwayRunner3D.exe`, or add its folder to your system `PATH`. The DLL architecture must match your compiler.

Run:

```bash
./SubwayRunner3D.exe
```

### Build with CMake

```bash
cmake -S . -B build
cmake --build build --config Release
```

On Windows, run the executable from the build output directory (often `build/Release/` for Visual Studio generators).

## Build on Ubuntu / Debian

Install the dependencies:

```bash
sudo apt update
sudo apt install build-essential freeglut3-dev libglu1-mesa-dev
```

Compile and run:

```bash
g++ -std=c++11 -O2 src/main.cpp -o SubwayRunner3D -lglut -lGLU -lGL
./SubwayRunner3D
```

## Controls

| Action | Keyboard | Mouse |
|---|---|---|
| Start game | Enter | Left-click |
| Move left | A / Left Arrow | Left-click left third of the window |
| Move right | D / Right Arrow | Left-click right third of the window |
| Jump | Space / W / Up Arrow | Left-click center third |
| Slide | S / Down Arrow | Right-click |
| Pause / resume | P | Middle-click |
| Restart | R | Left-click after game over |
| Quit | Esc | — |

## Gameplay tips

- A yellow/red barrier can be jumped over.
- A blue overhead beam must be slid under.
- A train must be avoided by moving to another lane.
- Gold rings add coins and bonus score.

## Project structure

```text
SubwaySurfers3D/
├── src/
│   └── main.cpp
├── docs/
│   └── PROJECT_NOTES.md
├── .gitignore
├── CMakeLists.txt
├── LICENSE
└── README.md
```

## GitHub upload

1. Create a new repository on GitHub, for example `subway-runner-3d`.
2. Choose **Public** if your instructor requires a public repository.
3. Upload the contents of this project folder (not just the ZIP file).
4. Commit the files.
5. Copy the repository URL and add it to the final PDF report.

## Limitations

- The game uses simple geometric models rather than detailed character or train assets.
- The best score is kept only while the program is running; it is not saved to disk.
- Mouse movement uses click zones rather than drag gestures.
