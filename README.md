# Rubik's Cube (C++ / WebAssembly)

Interactive 3D Rubik’s Cube built with **C++**, rendered with **WebGL**, and compiled to the browser using **Emscripten/WebAssembly**.

## Features

- 3D cube rendering in browser (WebGL)
- Rubik’s cube state model in C++ (`CubeState`)
- Keyboard controls for face turns (`U D L R F B` + prime turns)
- Camera controls (arrow keys + mouse drag)
- Optional auto-rotate toggle
- Lightweight local run workflow (no Docker required)

## Demo Controls

### Cube Moves

- `U D L R F B` — clockwise face turns
- `Shift + U/D/L/R/F/B` — counter-clockwise turns

### Camera

- `Mouse Drag` — rotate whole cube view
- `Arrow Keys` — rotate whole cube view
- `A` — toggle auto-rotation

## Quick Start (Run Locally)

If `wasm/build/rubiks.html` is already committed, you can run the game immediately:

```cmd
cd wasm\build
py -m http.server 8080
```

Then open:

```text
http://localhost:8080/rubiks.html
```

> Note: open via `http://localhost`, not `file://`, because browsers restrict WebAssembly file loading from disk.

## Build From Source

### Prerequisites

- Windows + Command Prompt / PowerShell
- [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html)

### Build Steps

From repository root:

```cmd
cd emsdk
emsdk_env.bat
cd ..\wasm
build.bat
```

Build artifacts are generated in:

- `wasm/build/rubiks.html`
- `wasm/build/rubiks.js`
- `wasm/build/rubiks.wasm`

## Project Structure

- `core/cube_state.hpp`, `core/cube_state.cpp` — Rubik’s cube state and move logic
- `wasm/main.cpp` — Emscripten app entry + input handling
- `wasm/renderer_emscripten.hpp`, `wasm/renderer_emscripten.cpp` — WebGL rendering and camera controls
- `wasm/index.html` — app shell and on-screen key guide
- `wasm/build.bat` — Windows build script
- `tests/cube_state_test.cpp` — cube-state logic tests

## Troubleshooting

- **`emcc` not found**: ensure Emscripten environment is activated (`emsdk_env.bat` / `emsdk_env.ps1`).
- **Blank page**: run through a local server and hard-refresh the browser.
- **Old visuals still showing**: rebuild and force refresh (`Ctrl + F5`).

## Roadmap

- Smooth turn animations (instead of instant face snaps)
- Scramble/reset UI actions
- Solved-state detection + status indicator
- Improved camera zoom/orbit ergonomics

## License

This project is licensed under the MIT License. See `LICENSE` for details.
