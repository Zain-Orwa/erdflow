# Building ERDFlow

ROADMAP Phase 1 task 10: document Windows and Linux build expectations.

## Requirements

| | Minimum | Notes |
|---|---|---|
| C++ | C++20 | ADR-004 |
| CMake | 3.21 | needed for `qt_add_executable` and preset support |
| Qt | 6.5 (Widgets) | desktop target only |
| Compiler | GCC 11+, Clang 14+, MSVC 19.30+ | all build the core cleanly with the shared warning set |

## Common

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Useful options:

| Option | Default | Effect |
|---|---|---|
| `ERDFLOW_BUILD_DESKTOP` | `ON` | build the Qt application |
| `ERDFLOW_BUILD_TESTS` | `ON` | build and register `erdflow_tests` |
| `ERDFLOW_WARNINGS_AS_ERRORS` | `OFF` | turn on for CI |

## Core-only builds

The domain, application and test targets need no Qt at all:

```bash
cmake -B build-core -DERDFLOW_BUILD_DESKTOP=OFF
cmake --build build-core
```

This is the fast path for CI and the practical check that the architectural
boundary still holds. If this configuration ever fails, something below the
presentation layer has started depending on Qt.

## macOS

```bash
brew install cmake qt
cmake -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
open build/bin/ERDFlow.app
```

Apple Silicon and Intel are both supported. For a universal binary, add
`-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`.

## Linux

Qt from the distribution packages:

```bash
sudo apt install cmake g++ qt6-base-dev
cmake -B build
cmake --build build
./build/bin/ERDFlow
```

On distributions whose Qt 6 is older than 6.5, install from the Qt online
installer and point `CMAKE_PREFIX_PATH` at it:

```bash
cmake -B build -DCMAKE_PREFIX_PATH=$HOME/Qt/6.8.0/gcc_64
```

## Windows

With Visual Studio 2022 and Qt installed via the Qt online installer:

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_PREFIX_PATH="C:/Qt/6.8.0/msvc2022_64"
cmake --build build --config Debug
.\build\bin\Debug\ERDFlow.exe
```

Before distributing, run `windeployqt` against the built executable so the Qt
runtime is bundled.

## Troubleshooting

**`Qt 6 Widgets not found — skipping erdflow_desktop`**
CMake could not locate Qt. This is a warning rather than an error by design:
the core still builds. Set `CMAKE_PREFIX_PATH` to the directory containing
`lib/cmake/Qt6`.

**Warnings on a newer compiler**
The shared warning set is intentionally strict, including `-Wconversion`.
Report the warning rather than silencing it locally — narrowing around
128-bit ids and byte packing is the class of bug those flags exist to catch.
