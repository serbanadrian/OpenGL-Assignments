# Assignment 03 - Rotating Dice

> Create a 6 sided dice. (1p)

The instructor's demonstration shows a white six-sided die with black pips
rotating automatically in a 3D scene. Phase 0 opens a 1280 x 720 window
titled **OpenGL - Assignment 03 - Rotating Dice**. It clears to dark teal
(0.18, 0.28, 0.28, 1.0) with depth testing enabled. Geometry, shaders
and animation are planned for later phases.

## Build and run

Use Windows x64, an OpenGL 3.3 Core driver, CMake 3.24 or newer, Ninja
and MSYS2 UCRT64 GCC/G++, Python 3 and GDB. The presets expect the UCRT64
tools under `C:/msys64/ucrt64/bin`. Start in the repository root.
Close each normal run with Escape or the window close button.

### PowerShell

~~~powershell
Set-Location .\Assignment-03-RotatingDice
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
.\build\debug\rotating_dice.exe
.\build\release\rotating_dice.exe
.\build\debug\rotating_dice.exe --smoke-test
.\build\release\rotating_dice.exe --smoke-test
~~~

### Git Bash

~~~bash
cd Assignment-03-RotatingDice
export PATH="/c/msys64/ucrt64/bin:$PATH"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
./build/debug/rotating_dice.exe
./build/release/rotating_dice.exe
./build/debug/rotating_dice.exe --smoke-test
./build/release/rotating_dice.exe --smoke-test
~~~

The C++17 project uses GLFW 3.4, GLAD 0.1.36 generated for OpenGL 3.3
Core and GLM 1.0.1. GLSL 330 Core is the planned shader target. Initial
configuration needs GitHub access. CMake downloads upstream ZIPs to
`build/downloads/` and verifies the SHA-256 pins in CMakeLists.txt
during download and FetchContent extraction. Each preset compiles locally.
The procedural pip design requires no image assets.

## Validation and debugging

A graphical desktop is required. The smoke test checks the actual core
context, drawable size, viewport, depth state and a back-buffer pixel
(within one 8-bit level of the requested clear color). It swaps buffers,
checks errors and shuts down. Exit 0 means success. A normal run updates
the viewport from the drawable size and waits for events while minimized.

Open this assignment folder directly in VS Code with the Microsoft C/C++
extension. Ctrl+Shift+B configures and builds Debug. Run Task also offers
Assignment 03 - Build Release. Set a breakpoint in main, select
**Assignment 03 - Rotating Dice (GDB)** and press F5. The launcher uses
the assignment root as its working directory. For a terminal check run
`gdb --args ./build/debug/rotating_dice.exe --smoke-test` and enter
`break main`, `run` and `continue`.

## Development roadmap

- **Phase 0 - Project Initialization** (implemented, manual acceptance pending).
  Independent build, context, clear and presentation, and smoke tests.
- **Phase 1 - Dice Geometry & Rendering** (planned). Cube geometry, face
  identifiers, UV coordinates, correct pip patterns from one to six with
  opposite faces summing to seven, procedural fragment shader, antialiasing
  and Phong lighting.
- **Phase 2 - Animation & Validation** (planned). Frame-rate-independent
  automatic rotation, pause/resume, reset, manual rotation, zoom and
  automated regression tests.
- **Phase 3 - Final Submission** (planned). Fresh-clone reproducibility,
  documentation, screenshots, a 15-20 second demonstration and packaging.

The university upload limit is 20 MB. Keep the source ZIP strictly below
20,000,000 bytes, preferably below 15,000,000 bytes. Preserve complete
source and visual evidence. No large animated GIF is required.
