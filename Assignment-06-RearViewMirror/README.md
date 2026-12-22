# Assignment 06 - Rear View Mirror

The goal is to show the scene behind the viewer in a mirror at the top of
the main window. The instructor's requirement is:

> Using framebuffers, create a mirror that displays the back of the scene, similar to a car's rear view mirror. The mirror should be placed at the top of the main window. (1p)

**Phase 0** establishes an independent build and a minimal OpenGL application.
It opens a 1280 x 720 window titled `OpenGL - Assignment 06 - Rear View Mirror`,
prints driver information, clears to dark gray and updates the viewport when
the framebuffer changes size. Press Escape to close. The mirror, scene and
shaders have not been implemented.

## Requirements

Use Windows x64 with an OpenGL 3.3 Core driver, CMake 3.24 or newer on PATH,
and MSYS2 UCRT64 GCC/G++, Ninja and Python 3. The presets and local debugger
configuration assume `C:/msys64/ucrt64/bin`. Adjust CMakePresets.json and
.vscode/launch.json for a different installation. The shell commands below
only change PATH for the current session.

The project uses C++17 and targets GLSL 330 Core for later phases. CMake
fetches [GLFW 3.4](https://github.com/glfw/glfw/tree/3.4),
[GLAD 0.1.36](https://github.com/Dav1dde/glad/tree/v0.1.36),
[GLM 1.0.1](https://github.com/g-truc/glm/tree/1.0.1) and
[stb_image 2.34](https://github.com/nothings/stb/tree/21866938dc8288aec83f31bb02e655a0d3847cd7).
The first configure needs HTTPS access to codeload.github.com. CMake checks
SHA-256 hashes and caches source archives in build/downloads. GLAD generates
the 3.3 Core loader from its bundled specification. Use the build presets
to enable Python UTF-8 mode. No other assignment is required.

## Configure, build and run

Start in the repository root. Skip the first line if already in the
assignment folder. Close each interactive window before starting the next.

### PowerShell

~~~powershell
Set-Location .\Assignment-06-RearViewMirror
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
.\build\debug\rear_view_mirror.exe
.\build\release\rear_view_mirror.exe
~~~

### Git Bash

~~~bash
cd Assignment-06-RearViewMirror
export PATH="/c/msys64/ucrt64/bin:$PATH"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
./build/debug/rear_view_mirror.exe
./build/release/rear_view_mirror.exe
~~~

### One-frame smoke test

Run from the assignment folder in either shell after building:

~~~sh
./build/debug/rear_view_mirror.exe --smoke-test
./build/release/rear_view_mirror.exe --smoke-test
~~~

The test requires a graphical desktop. It loads OpenGL, checks the core
profile and drawable size, clears and swaps one frame, then checks for GL
errors. Success exits with code 0. Initialization or GL errors return a
nonzero code. Check the title, color, resize and Escape behavior interactively.

## VS Code and GDB

Open **Assignment-06-RearViewMirror** directly with the Microsoft C/C++
extension installed. Ctrl+Shift+B configures and builds Debug. Run Task also
offers Assignment 06 - Build Release. Set a breakpoint in main and press F5
with Assignment 06 - Rear View Mirror (GDB) selected. The launcher sets the
working directory and UCRT64 runtime PATH. The repository-level tasks still
target Assignment 04.

For a terminal check, run `gdb --args ./build/debug/rear_view_mirror.exe --smoke-test`
and enter `break main`, `run` and `continue`.

## Layout and planned phases

- src/ contains the window loop and the single stb_image implementation unit.
- include/, shaders/, assets/, tests/ and docs/ reserve space for later work.
- CMakeLists.txt and CMakePresets.json define the independent Ninja builds.
- .vscode/ holds local tasks and debugger settings. build/debug and
  build/release contain generated files only.

Proposed sequence after Phase 0:

1. Establish a scene with distinguishable front and rear views.
2. Render the rear view into an off-screen framebuffer.
3. Display its color texture in a top-of-window mirror overlay.
4. Validate orientation, resizing and controls, then prepare submission evidence.
