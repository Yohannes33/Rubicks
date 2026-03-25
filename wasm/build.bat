@echo off
REM Build script for Emscripten (Windows). Requires emsdk in PATH (emcc available).
setlocal
set "SCRIPT_DIR=%~dp0"
pushd "%SCRIPT_DIR%"
if "%EMCC%"=="" (
  set "EMCC=emcc"
)
if not exist build mkdir build

echo Building WebAssembly demo...
%EMCC% main.cpp renderer_emscripten.cpp ..\core\cube_state.cpp -I.. -O2 -s WASM=1 -s FULL_ES2=1 -s USE_WEBGL2=0 --shell-file index.html -o build/rubiks.html

if %ERRORLEVEL% NEQ 0 (
  echo Build failed.
  exit /b %ERRORLEVEL%
)

echo Build completed: open build\rubiks.html in a browser (use a local server).
popd
endlocal
