
# Rubik's Cube (WebAssembly)

This project now uses WebAssembly and WebGL so you can run it in the browser.

## What is kept in the repo
- `wasm/main.cpp` — Emscripten entry point
- `wasm/renderer_emscripten.cpp` / `wasm/renderer_emscripten.hpp` — WebGL cube renderer
- `wasm/index.html` — browser page with the canvas
- `wasm/build.bat` — Windows build script

## What was removed
- Native desktop OpenGL files were deleted so the repo stays focused on the browser version.

## Beginner setup steps

### 1) Install Emscripten
You need the Emscripten SDK so `emcc` is available.

Typical setup:
1. Install or clone the Emscripten SDK.
2. Open the Emscripten shell or run the SDK activation script.
3. Confirm `emcc` works:

```cmd
emcc --version
```

If that prints a version, you are ready.

### 2) Build the demo
From the repo root:

```cmd
cd wasm
build.bat
```

This creates output files in `wasm\build\`.

### 3) Run it in a browser
Browsers usually block WebAssembly files opened directly from disk, so use a local web server.

From `wasm\build`:

```cmd
python -m http.server 8000
```

Then open:

```text
http://localhost:8000/rubiks.html
```

## If something fails
- If `emcc` is not recognized, Emscripten is not activated yet.
- If the page is blank, make sure you opened it through `http://localhost:8000/` and not by double-clicking the file.
- If the build script fails, copy the error output and I can help fix it.
