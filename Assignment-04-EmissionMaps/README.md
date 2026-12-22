# OpenGL Emission Maps

Master's graphics assignment for exercises 4.1 (static emission) and 4.2
(scrolling and fading). Phase 1 provides only the OpenGL context and clear loop.
Lighting, shaders, textures and animation are pending. The shader target is GLSL 330 Core.

## Prerequisites

Use Windows with an OpenGL 3.3 Core driver, CMake 3.24+, and MSYS2 UCRT64
GCC/G++ (C++17), Ninja and Python 3. Use GDB and VS Code with the Microsoft
C/C++ extension (ms-vscode.cpptools) for debugging.
The presets and .vscode/launch.json assume C:/msys64/ucrt64/bin.
Adjust both for a different installation. Keep cmake on PATH.

## Build and run

In PowerShell at the assignment folder, use the following commands. The PATH
change only affects this session and supplies the GCC runtime DLLs.

~~~powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
.\build\debug\emission_maps.exe --smoke-test
.\build\release\emission_maps.exe --smoke-test
.\build\debug\emission_maps.exe
~~~

The one-frame test prints OpenGL version, renderer, vendor and GLSL version,
checks for a 3.3+ core context and GL errors, then exits (0 on success).
The driver may report a higher GLSL version. For manual verification, expect a
1280 x 720 window titled OpenGL Emission Maps. Resize it and check that dark
gray fills the framebuffer. Press Escape to close. Omit --smoke-test on the
Release executable to run it interactively too.

## Debugging

Open the repository or assignment folder in VS Code. Ctrl+Shift+B configures and builds
Debug. Run Task also offers Assignment 04 - Build Release. Set a breakpoint in main and press
F5 to build Debug and launch GDB. Alternatively run
`gdb --args .\build\debug\emission_maps.exe` and enter `break main`, then `run`.

## Dependencies and layout

First configure needs HTTPS access to codeload.github.com. CMake verifies
SHA-256 hashes, caches archives in build/downloads and uses FetchContent to
extract sources under build/<preset>/_deps. Both presets use Ninja and UCRT64.
No prebuilt MSVC libraries or global dependency installs are used.

- [GLFW 3.4](https://github.com/glfw/glfw/tree/3.4) manages windows and contexts.
- [GLAD 0.1.36](https://github.com/Dav1dde/glad/tree/v0.1.36) generates OpenGL
  3.3 Core bindings from bundled XML. Use the build presets so Python reads UTF-8.
- [GLM 1.0.1](https://github.com/g-truc/glm/tree/1.0.1) supplies header-only math.
- [stb_image 2.34](https://github.com/nothings/stb/tree/21866938dc8288aec83f31bb02e655a0d3847cd7)
  is compiled once in src/stb_image.cpp for future texture loading.

src/main.cpp contains the smoke test. include/, shaders/, assets/ and docs/
reserve space for headers, GLSL, resources and assignment notes. .vscode/
holds tasks and launch settings. CMakeLists.txt defines targets and pins,
CMakePresets.json defines builds, and .gitignore excludes build/ and local presets.

