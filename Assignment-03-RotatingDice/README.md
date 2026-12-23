# Assignment 03 - Rotating Dice

> Create a 6 sided dice. (1p)

The instructor's demonstration shows a white six-sided die with black pips
rotating automatically in a 3D scene. Phase 1 shows a static die with faces 1, 2 and 3
visible in a 1280 x 720 window titled **OpenGL - Assignment 03 - Rotating Dice**.
The background remains dark teal (0.18, 0.28, 0.28, 1.0). Run from the
assignment directory to resolve the shader paths. Escape and window close
are the only controls.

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
Core and GLM 1.0.1. GLSL 330 Core is the shader target. Initial
configuration needs GitHub access. CMake downloads upstream ZIPs to
`build/downloads/` and verifies the SHA-256 pins in CMakeLists.txt
during download and FetchContent extraction. Each preset compiles locally.
The procedural pip design requires no image assets.

## Static renderer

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

The fixed model applies -34 degrees about Y then +24 about X. The camera
looks at the origin from (0,0,10.6), with +Y up, 45 degree vertical FOV
and clipping distances 0.1 and 50. Below 1:2 aspect the camera pulls back
and extends the far plane as needed. Projection uses drawable pixels.

## Validation and debugging

A graphical desktop is required. The smoke test checks the actual core
context, drawable size, viewport, depth state and a back-buffer pixel
(within one 8-bit level of the requested clear color). It swaps buffers,
checks errors and shuts down. Exit 0 means success. A normal run updates
the viewport from the drawable size and waits for events while minimized.

The smoke test also reads the uploaded VBO and validates 36 vertices,
12 triangles, six IDs, normals, winding, bounds and UV corners. It renders
the default and alternate views, six orthographic faces and two actual
window resizes through the same renderer. The normal view and its viewport
are restored before presentation. Use a writable project directory.

The face tests center a 480-pixel square at the initial 1280 x 720 size.
Independent 3 x 3 masks specify pip centers. More than one pixel from the
ideal edge, red must be below 35 in pips or above 120 on the body. Samples
below 85 estimate disk area and centroid. Centers and equivalent radii
must be within one pixel and both diameters within two pixels to allow
rasterization rounding. Each pip needs at least eight intermediate edge
samples. Away from boundaries, the shared diagonal permits three levels
of lighting variation. The perspective checks compare projected surface
depth within 0.00025, require occlusion of rear centers and at least 35
levels of contrast between body samples. The die should cover 25-40% of
height, adjusted for extremely narrow windows.

Run the isolated missing-shader tests after building both presets.

~~~sh
cmake -DPRESET=debug -P tests/MissingResources.cmake
cmake -DPRESET=release -P tests/MissingResources.cmake
~~~

Each missing shader must cause exit 1 and identify its path. The script
exits 0 on success. Debug and Release passed on AMD Radeon Graphics with
OpenGL 3.3 Core. All 21 pips were detected with radii 45.54-45.61 pixels.
Actual drawable heights occupied were 33.89% at 1280 x 720, 33.83% at
800 x 600 and 33.89% at 600 x 900. Driver precision may vary.

Smoke tests write PPM readbacks in ignored `build/phase1/`. The local
diagnostic PNG conversions include default.png, alternate.png, face-1.png
through face-6.png, faces.png (contact sheet), resize-800x600.png and
resize-600x900.png. Only the PPMs are regenerated by the application.
No animation, zoom, rounded corners or silhouette antialiasing yet.

Open this assignment folder directly in VS Code with the Microsoft C/C++
extension. Ctrl+Shift+B configures and builds Debug. Run Task also offers
Assignment 03 - Build Release. Set a breakpoint in main, select
**Assignment 03 - Rotating Dice (GDB)** and press F5. The launcher uses
the assignment root as its working directory. For a terminal check run
`gdb --args ./build/debug/rotating_dice.exe --smoke-test` and enter
`break main`, `run` and `continue`.

## Development roadmap

- **Phase 0 - Project Initialization** (accepted and merged, 10/10 manual PASS).
  Independent build, context, clear and presentation, and smoke tests.
- **Phase 1 - Dice Geometry & Rendering** (implemented, 22 manual checks pending). Cube geometry, face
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
