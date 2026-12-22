# Assignment 06 - Rear View Mirror

The goal is to show the scene behind the viewer in a mirror at the top of
the main window. The instructor's requirement is:

> Using framebuffers, create a mirror that displays the back of the scene, similar to a car's rear view mirror. The mirror should be placed at the top of the main window. (1p)

**Phase 1** renders a warehouse with a movable camera. The rear view is
available to deterministic tests. Framebuffer objects, mirror rendering and
the overlay are reserved for later phases. The 1280 x 720 window retains the
title `OpenGL - Assignment 06 - Rear View Mirror`.

## Controls and orientation

| Input | Action |
| --- | --- |
| W / S | Move forward / backward horizontally |
| A / D | Strafe left / right |
| Mouse | Look around, with pitch limited to +/-89 degrees |
| Wheel | Adjust vertical field of view from 20 to 75 degrees |
| R | Reset position, yaw, pitch and field of view on a press |
| Escape | Close |

The right-handed world uses +Y up. The camera starts at (0, 1.6, 0) looking
along -Z, with yaw -90 degrees, pitch 0 and vertical FOV 45 degrees. Right is
normalized forward cross world up. Local up is right cross forward.
Camera::rearView() looks along negative forward with the same local up, without
changing the camera or applying a horizontal image flip. At reset, world +X
therefore appears on the left in the rear view. Turn around to see these
objects interactively.

Movement normalizes diagonal input and uses 3.5 units per second with a
50 ms delta cap after stalls. The first pointer sample sets the origin.
Minimized windows wait for events and reset timing. Each drawable frame uses
the current pixel dimensions for the viewport and perspective aspect ratio.
Near and far distances are 0.1 and 80. There is no collision detection.
The camera can pass through geometry and leave the warehouse.

## Scene layout

Centers are in world units. Sizes below are cube side lengths. Yaw is a
right-handed rotation about +Y in degrees.

| Crate | Center (x, y, z) | Side | Yaw |
| --- | --- | ---: | ---: |
| Front left timber | (-2.6, 0.9, -6.5) | 1.8 | -8 |
| Timber above it | (-2.6, 2.5, -6.5) | 1.4 | 12 |
| Front right timber | (2.5, 0.8, -6.2) | 1.6 | 9 |
| Far right timber | (4.8, 1, -8.5) | 2 | 8 |
| Far left timber | (-5.8, 0.75, -9) | 1.5 | -12 |
| Rear blue | (2.4, 1, 6.3) | 2 | -12 |
| Rear red | (-2.7, 0.85, 6.2) | 1.7 | 18 |
| Red above it | (-2.7, 2.4, 6.2) | 1.4 | 6 |
| Rear timber | (5, 0.8, 9) | 1.6 | 24 |

The 24 x 24 floor is centered at the origin on y=0. Yellow strips at
x=+/-1.35 mark the aisle. Side walls at x=+/-10 and end walls at z=+/-12
enclose the bays under a ceiling at y=6. Slatted doors face the aisle from
z=+/-11.8. The suspended lamp at (0.6, 3.65, -6.5) measures 1.36 x 0.18 x 0.48.

## Renderer and asset provenance

`Scene::render(view, projection, cameraPosition)` draws into the currently
bound target. The application owns input, viewport, clears, depth testing
and buffer swaps. One VAO/VBO provides position, normal and UV attributes.
The floor uses the top six vertices of the same mesh. The GLSL 330 Core
shaders use world-space Phong lighting with inverse-transpose normals,
ambient and Lambert terms and a view-dependent reflection term. Each material
sets tint, specular strength and shininess. No specular image is needed.
The white lamp marker uses a flat color. There are no shadows or post effects.
Resource destructors run while the context is current.

The two supplied 512 x 512 RGB PNGs in assets/textures/ are original procedural
assets. No downloaded artwork or texture from another assignment is used.
The Python standard-library generator uses seed 6031, sinusoidal grain,
plank seams, rails, a diagonal brace and circular fasteners for crate.png.
Noise, aggregate specks and edge grooves form concrete.png. The blue and red
variants use shader tints. stb_image flips rows for lower-left UVs, followed
by linear filtering and mipmaps. GL_REPEAT tiles the floor 12 times per axis.

Regeneration is optional. From the assignment folder in PowerShell:

~~~powershell
C:/msys64/ucrt64/bin/python.exe tools/generate_textures.py
~~~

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

### Deterministic rendering tests

Run from the assignment folder in either shell after building:

~~~sh
./build/debug/rear_view_mirror.exe --smoke-test
./build/release/rear_view_mirror.exe --smoke-test
~~~

Run from the assignment folder with shaders/ and assets/ present. A graphical
desktop and writable build/ are required. The test checks reset and renders
forward, rear and alternate views in sequence into the default back buffer.
The alternate pose is (5.8, 1.6, 0), yaw -138 and pitch -6. Readback checks
depth coverage and RGB range. Projected 9 x 9 patches on the crates, lamp
and floor require at least 50 matching color and depth samples each.
More than 10% of front/rear pixels must differ by over 15 in an RGB channel.
These checks target the startup view and do not establish exact material accuracy.
Exit 0 indicates success. Captures overwrite build/phase1/{forward,rear,alternate}.ppm.

Test missing resources in isolated directories under build/phase1:

~~~sh
cmake -DPRESET=debug -P tests/MissingResources.cmake
cmake -DPRESET=release -P tests/MissingResources.cmake
~~~

Each script expects the child to return 1 and name the absent shader or texture.

## VS Code/ and GDB

Open **Assignment-06-RearViewMirror** directly with the Microsoft C/C++
extension installed. Ctrl+Shift+B configures and builds Debug. Run Task also
offers Assignment 06 - Build Release. Set a breakpoint in main and press F5
with Assignment 06 - Rear View Mirror (GDB) selected. The launcher sets the
working directory and UCRT64 runtime PATH. The repository-level tasks still
target Assignment 04.

For a terminal check, run `gdb --args ./build/debug/rear_view_mirror.exe --smoke-test`
and enter `break main`, `run` and `continue`.

## Project structure and roadmap

src/ and include/ contain the application, renderer, camera, shader and mesh
helpers and smoke checks. shaders/ contains the GLSL pair. assets/textures/
contains the generated PNGs. tools/ and tests/ contain the generator and
failure tests. CMake presets and .vscode/ define independent local builds.

- Phase 0: Project Initialization.
- Phase 1: 3D Scene and Camera (current).
- Phase 2: Framebuffer Implementation.
- Phase 3: Rear View Rendering.
- Phase 4: Mirror Refinement and Validation.
- Phase 5: Final Submission.
