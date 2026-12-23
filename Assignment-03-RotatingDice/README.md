# Assignment 03 - Rotating Dice

> Create a 6 sided dice. (1p)

A white die rotates around two axes against a dark teal background.
Faces 1, 2 and 3 appear first in the 1280 × 720 window.

![Initial OpenGL presentation](media/screenshots/01-default-presentation.png)

[20-second demonstration](media/demonstration.mp4) · [All six faces](media/screenshots/03-all-six-faces.png) · [Validation](VALIDATION.md) · [Third-party notices](THIRD_PARTY_NOTICES.md)

**Completed, validated and ready for LMS submission.**

User-confirmed manual acceptance totals **82/82 PASS**, with 0 failed and
0 pending. Phase 0 earned 10/10 PASS, Phase 1 22/22 PASS, Phase 2 30/30 PASS
and Phase 3 20/20 PASS.

## Controls

| Input | Action |
| --- | --- |
| Space | Pause or resume automatic rotation |
| Up / Down | Increase / decrease X angle |
| Left / Right | Decrease / increase Y angle |
| Wheel up / down | Move closer / farther |
| R | Restore both angles and default zoom, retaining pause state |
| Escape or window close | Exit |

Automatic rotation starts enabled at +24 degrees/s about X and +42
degrees/s about Y. Held arrows add 90 degrees/s per axis, even while
paused. Opposite directions cancel. Space and R ignore key repeats.
Reset skips movement on its presentation frame, even with an arrow held.

DiceController integrates explicit elapsed seconds into bounded double
angles. The loop uses GLFW's monotonic clock. The initial frame and first
frame after waiting on a minimized or empty window advance by zero.
Paused frames still refresh the timer. Nonpositive and nonfinite intervals
are ignored. The 0.1 s cap intentionally drops excess time during stalls.

## Build and run

Use Windows x64, an OpenGL 3.3 Core driver, CMake 3.24 or newer, Ninja
and MSYS2 UCRT64 GCC/G++, Python 3 and GDB. The presets expect the UCRT64
tools under `C:/msys64/ucrt64/bin`. Start in the repository root or the folder containing the extracted project.
Run from the assignment folder for relative shader paths.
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
Core and GLM 1.0.1. GLSL 330 Core is the shader target. Initial
configuration needs GitHub access. CMake downloads upstream ZIPs to
`build/downloads/` and verifies the SHA-256 pins in CMakeLists.txt
during download and FetchContent extraction. Each preset compiles locally.
The procedural pip design requires no image assets.

## Renderer and framing

The 36 vertices form 12 triangles with 21 procedural pips in total.
Dice owns a VAO and static VBO. The cube spans -1 to +1 on each axis.
Each face has two outward counterclockwise triangles and its own unit
UV square. U runs right, V runs up and U cross V points outward.
Opposite pairs 1/6, 2/5 and 3/4 each sum to seven.

| Pips | Normal | U | V |
| --- | --- | --- | --- |
| 1 | +Z | +X | +Y |
| 2 | +Y | +X | -Z |
| 3 | +X | -Z | +Y |
| 4 | -X | +Z | +Y |
| 5 | -Y | +X | +Z |
| 6 | -Z | -X | +Y |

An integer attribute and flat varying carry the pip count. The fragment
shader evaluates seven circles of radius 0.095 on a 0.25/0.50/0.75 grid
before selecting the pattern. Each circle uses fwidth of signed distance
and smoothstep for a pixel-scale transition. Two and three follow the
lower-left to upper-right diagonal. Six has two columns of three.

World-space Phong uses inverse-transpose normals, a neutral light at
(-3,4,5), ambient 0.38, diffuse 0.62, shininess 32 and body/pip specular
strengths 0.18/0.03. Backlit fragments receive no specular term. The
off-white body and near-black pips use no textures. Depth testing and
back-face culling are enabled.

Each frame builds Rx * Ry from the current angles. At startup this applies
-34 degrees about Y then +24 about X, around the origin. The camera looks
from +Z toward the origin with +Y up, a fixed 45 degree vertical FOV and
the drawable aspect ratio. Wheel steps change requested distance by 0.8
within 6.5 to 18 units, starting at 10.6. Zoom never scales the mesh.

For aspect a, retain the Phase 1 distance divided by min(1, 2a), using
the current zoom request. Also fit a sphere of radius sqrt(3) inside 95%
of the narrower half-frustum width. The larger distance drives both the
view and lighting. This can temporarily limit close zoom in portrait
windows. Resizing leaves the request intact. Near/far are 0.1/50 until
distance exceeds 46, then distance +/-4 protects depth precision.

## Validation and debugging

The smoke commands above require a graphical desktop and writable directory.
They exercise controller math, VBO geometry, all pips, shading, depth,
animation, zoom, resizing, presentation and cleanup. Expect exit 0.
Run both negative tests after building. Each missing shader should cause
application exit 1 and the test script should exit 0.

~~~sh
cmake -DPRESET=debug -P tests/MissingResources.cmake
cmake -DPRESET=release -P tests/MissingResources.cmake
~~~

Open this assignment folder directly in VS Code with the Microsoft C/C++
extension. Ctrl+Shift+B configures and builds Debug. Run Task also offers
Assignment 03 - Build Release. Set a breakpoint in main, select
**Assignment 03 - Rotating Dice (GDB)** and press F5. The launcher uses
the assignment root as its working directory. For a terminal check run
`gdb --args ./build/debug/rotating_dice.exe --smoke-test` and enter
`break DiceController::update`, `run`, `disable 1` and `continue`.

## Submission and structure

The primary LMS Source ZIP contains this folder. See `src/` and `include/`
for C++ implementation and headers, `shaders/` for GLSL, `tests/` for
automated checks, CMake files and `.vscode/` for builds, `media/` for six
PNGs and the MP4, `tools/` for their generation, and `licenses/` for notices.
The optional Win64 ZIP contains the executable, shaders, launcher, directions
and notices. Extract it fully and run `Launch.cmd`. Both archives and SHA-256
sidecars are local outputs in `build/submission/` outside the source package.

## Reproduce the media

After Release build and smoke test, run in PowerShell from this folder
with UCRT64 on PATH. Windows Media Foundation H.264 encode/decode and
GDI+ are required for video. These commands overwrite the selected media.

~~~powershell
python tools/screenshots.py
g++ -O3 -std=c++17 -DNDEBUG -Iinclude -Ibuild/release/_deps/glad-build/include -Ibuild/release/_deps/glm-src -Ibuild/release/_deps/glfw-src/include tools/Movie.cpp build/release/CMakeFiles/rotating_dice.dir/src/Dice.cpp.obj build/release/CMakeFiles/rotating_dice.dir/src/DiceController.cpp.obj build/release/CMakeFiles/rotating_dice.dir/src/Shader.cpp.obj build/release/_deps/glfw-build/src/libglfw3.a build/release/_deps/glad-build/libglad.a -lopengl32 -lgdi32 -lmfplat -lmfreadwrite -lmfuuid -lole32 -lgdiplus -luuid -o build/movie.exe
.\build\movie.exe
.\build\movie.exe inspect
~~~

The PNG tool copies pixels from smoke readbacks, cropping background for
the contact sheets and padding the landscape view for comparison. The
video utility links production objects, advances DiceController at 1/30 s,
reads the framebuffer and adds captions offline. Inputs are scripted.
The inspector decodes all frames and saves samples under `build/`.

## Limits

Validation covers one Windows x64 GPU and driver. Rasterization and encoded
bytes can vary. The silhouette has sharp edges without antialiasing.
Long stalls drop time and narrow windows can temporarily increase camera
distance. See [the report](VALIDATION.md) for measurements and the checklist.
