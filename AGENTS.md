# AGENTS.md

## Project
- Barsy is a C++17 Qt 6 Widgets Windows desktop app built with CMake. No tests, lint/format config, or CI exist yet.
- Entrypoint: `src/main.cpp` creates the `QApplication` and opens `MainWindow`.
- Main window UI lives in `src/gui/MainWindow.h` and `src/gui/MainWindow.cpp`.
- The include root is `src` (`target_include_directories(Barsy PRIVATE src)`), so use includes like `#include "gui/MainWindow.h"`.
- `CMAKE_AUTOMOC`/`AUTOUIC`/`AUTORCC` are enabled. Add every new source/header to `add_executable(Barsy WIN32 ...)` in `CMakeLists.txt`; classes using signals/slots need `Q_OBJECT`.

## Build (Windows)
- Requirements: Qt 6 Widgets and CMake >= 3.16 with a matching C++17 kit (MSVC or MinGW). Qt may not be on `PATH`; pass `-DCMAKE_PREFIX_PATH="C:/Qt/<version>/<kit>"` when configuring.
- Verified local toolchain (not on `PATH` by default): Qt 6.12.1 at `C:\Qt\6.12.1\mingw_64`, MinGW 15.1.0 at `C:\Qt\Tools\mingw1510_64\bin`, CMake 4.5.2 at `C:\Program Files\CMake\bin`, Ninja at `C:\Qt\Tools\Ninja`.
- Working configure/build (single-config MinGW): prepend `C:\Qt\Tools\mingw1510_64\bin;C:\Qt\6.12.1\mingw_64\bin;C:\Program Files\CMake\bin` to `PATH`, then:
  ```sh
  cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64" -DCMAKE_BUILD_TYPE=Debug
  cmake --build build -j
  ```
  The binary is `build/Barsy.exe`. With this generator, `cmake --build build --config Debug` is ignored; use `-DCMAKE_BUILD_TYPE` or pass `--config` with a multi-config generator.
- MSVC multi-config alternative: `cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/<version>/msvc2022_64"` then `cmake --build build --config Debug`.
- `windeployqt` runs automatically as a CMake post-build step on Windows, copying Qt DLLs, plugins and compiler runtime into the build directory, so the `.exe` can be launched directly from File Explorer.
- `build/` is generated and ignored; prefer a fresh build directory if the CMake cache references another machine/toolchain.

## Conventions
- Keep UI code in C++ Widgets (`.ui` files are optional but supported). Do not introduce QML unless requested.
- User-facing strings use `QStringLiteral` or `tr()`.
