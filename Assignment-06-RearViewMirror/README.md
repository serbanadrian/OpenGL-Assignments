# Assignment 06 - Rear View Mirror

The goal is to show the scene behind the viewer in a mirror at the top of
the main window. The instructor's requirement is:

> Using framebuffers, create a mirror that displays the back of the scene, similar to a car's rear view mirror. The mirror should be placed at the top of the main window. (1p)

**Phase 4** adds a rounded housing and skips hidden mirror rendering.
Manual acceptance passed for Phase 0 (10/10), Phase 1 (22/22), Phase 2
(24/24) and Phase 3 (33/33), totaling 89/89. Phase 4 automated checks
passed. All 39 Phase 4 manual checks remain pending. The 1280 x 720 window retains the
title `OpenGL - Assignment 06 - Rear View Mirror`.

## Controls and orientation

| Input | Action |
| --- | --- |
| W / S | Move forward / backward horizontally |
| A / D | Strafe left / right |
| Mouse | Look around, with pitch limited to +/-89 degrees |
| Wheel | Adjust vertical field of view from 20 to 75 degrees |
| R | Reset position, yaw, pitch and field of view on a press |
| M | Hide or show the mirror (visible on launch) |
| B | Switch between Refined (default) and Classic, even while hidden |
| F | Toggle horizontal inversion (enabled on launch), even while hidden |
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

### Three rendering passes

1. Render the rear view into the fixed 640 x 240 framebuffer before each
   visible overlay. Hidden frames draw only the forward scene. Restoring
   visibility refreshes the rear image before sampling it. Attachments and
   geometry remain allocated. Preview always draws the rear scene.
2. Render the forward scene into the window back buffer.
3. Draw the mirror before swapping. The noncopyable Mirror owns a static
   VAO/VBO with two counterclockwise triangles and a GLSL 330 Core program.
   It borrows the current attachment ID each draw. The vertex shader passes
   clip-space positions and bottom-left UVs directly. The fragment shader
   samples the lit RGB image once, optionally replacing u with 1-u. This
   puts red on the left and blue on the right by default. There is no
   vertical flip, additional image lighting or CPU readback in normal use.

For drawable dimensions W and H in pixels, use n = min(floor(W/20),
floor(H/10)). The image is 8n by 3n, centered horizontally with a top gap
of max(1, floor(H/45)) pixels. Whole blocks preserve 8:3 within 40% of
width and 30% of height. At 1280 x 720 Classic gives 512 x 192 at (384,512)
from the lower left, 16 pixels below the top. Skip the overlay if n is zero.
Resizing changes the viewport without allocating new geometry or attachments.

Refined keeps the same image dimensions and applies the top gap to the outer
housing. For image height H in pixels the wall t is floor((H+9)/19) clamped
to 1..32. The inner radius is floor((H+7)/14) clamped to 1..min(48,floor(H/2)).
Add t for the outer radius. Move the image down t and expand each side by t.
At startup the 532 x 212 housing has a 10 px wall, radii 14 and 24, and
a 16 px gap. The inner image starts at (384,502) from the lower left.

Both styles share a shader and quad. Classic samples the texture directly.
Refined evaluates a rounded rectangle distance in pixels and offsets it by
the wall thickness for concentric outer corners. A one-pixel smoothstep
transition separates the image from the dark rim and the housing from the
scene. Only the plastic receives a vertical gradient and upper highlight.
F reverses only the image. Refined uses straight alpha and additive blend
equations with source alpha and one minus source alpha for RGB. It then
disables blending and resets factors to ONE and ZERO.

The overlay binds framebuffer zero and draws without clearing, depth testing,
depth writes, culling or scissoring. It enables all color channels,
unbinds the VAO, program and unit-zero texture after drawing, restores the
full viewport and enables depth tests and writes for the next frame.
Settings last until exit. M, F and B respond only to presses. R resets only
the camera. Minimizing preserves the settings and pose.

### Off-screen rendering and diagnostic preview

Run either command from this assignment directory.

~~~sh
./build/debug/rear_view_mirror.exe --preview-rear
./build/release/rear_view_mirror.exe --preview-rear
~~~

Visible mirror frames render the scene twice. First,
the non-mutating rear view uses the current pose and a fixed 35 degree
vertical FOV, attachment aspect ratio (normally 8:3) and 0.1 to 80 clipping
range. Second, the window uses the forward view and wheel-controlled FOV.
Preview replaces the forward draw with a linear color blit from the actual
rear attachment, centered with bars as needed. Movement, mouse look, reset
and Escape work through the same callbacks. Zoom affects only the forward
lens. Preview bypasses the quad and always shows raw blue-left, red-right
orientation. M, F and B have no visible effect in this mode.

Framebuffer owns one FBO, a linear clamp-to-edge RGB8 2D texture without
mipmaps and a DEPTH_COMPONENT24 renderbuffer. Both read and draw select
COLOR_ATTACHMENT0. The noncopyable owner exposes the color texture for
later use. Allocation between passes checks both size limits, skips unchanged
sizes and swaps in a complete replacement only after validation. Invalid
sizes throw before allocation. New allocations leave unit zero, renderbuffer
and framebuffer unbound. Destruction precedes context shutdown.

Passes.hpp sets the target, viewport, depth test (LESS), depth and color
writes, clear values and texture unit zero. Only scene textures are sampled.
The window pass restores both bindings to zero and selects the back buffer.
Preview restores the read binding after the blit. Window resizing never
resizes the interactive 640 x 240 target. Iconified or empty windows wait
without drawing and restart movement timing on restoration.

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
Exit 0 indicates success. PPM readbacks overwrite matching names in build/phase4/.
The local phase3-*.ppm references were preserved before implementation.
They are optional development files and are absent on fresh clones.

Debug and Release passed on AMD Radeon Graphics with OpenGL 3.3 Core.
Both matched the Phase 3 Classic, non-inverted, rotated, forward (including hidden mirror), alternate, raw
rear and preview PPM files byte for byte in a separate hash comparison.
All four missing-resource tests passed in both builds.

The matching 1280 x 720 rear comparison uses the same 45 degree projection
and RGB8 precision with 24 depth bits. Across 921600 pixels, 1082 differed
(0.117405%), maximum channel delta 71, mean absolute delta 0.0136241.
Depth differed by at most one D24 step. Differences above one RGB level
were confined to row 329 from the top, where a slat underside meets the
shutter. The test allows one level for rounding elsewhere. At the projected
seam only, it allows up to 80 levels for the lit face versus underside.
Overall limits are 1% changed pixels and mean below 0.05 levels. Other
drivers may rasterize edges differently and need separate investigation.

The native panorama covered all 153600 pixels with geometry. Blue and red
probes matched 81/81 each and floor 72/81. Translation, yaw and pitch each
changed over 90000 pixels by more than 15 levels. Zoom and reset reproduced
the initial panorama exactly. The preview readback checks bars and alignment
at 1280 x 720. Three lifecycle cycles verify deleted handles and render at
320 x 120, 1280 x 720, 513 x 197 and 640 x 240. Zero, negative and over-limit
requests preserve the original image. GPU exhaustion was not forced.

Classic checks require a startup drawable of at least 640 x 240. Both native
orientations matched all 153600 pixels exactly. At 512 x 192 the CPU
bilinear reference differed at 8325 pixels (8.46863%) in each orientation.
Mean absolute channel error was 0.0312636 and maximum error was one level,
allowed for filtering and rounding to 8 bits. The test checks every outside
pixel and the complete depth buffer exactly, including with depth comparison
set to NEVER before the overlay. Red, blue and lower floor patches each
matched 81/81 in both orientations. Translation, yaw and pitch changed the
mirror. Zoom, reset and showing it again matched the initial crop exactly.

Actual drawable readbacks passed at 1280 x 720, 800 x 600, 600 x 900 and
1024 x 432. Additional layout-only tests include 1920 x 1080, 2560 x 1080,
tiny and zero sizes. These checks do not establish interactive high-DPI or
minimize/restore behavior. Local comparison.png combines diagnostic views.

### Phase 4 validation

The smoke test checks the actual rendering path with pass counters. Six
hidden frames yielded six forward draws, zero rear draws and zero overlays.
The first restored frame matched a separately rendered fresh framebuffer
exactly after translation, yaw, pitch and hidden style/inversion changes.
Twenty hide/show cycles preserved attachment IDs. Preview ignored all
three toggles. Empty drawable tests issued no passes.

At 1280 x 720 all 98080 opaque image pixels matched Classic exactly in
both orientations. Outside pixels, transparent corners and main depth were
unchanged. CPU distance and blend checks permit one 8-bit level for the
body or resampled image and two at transitions for interpolation plus
blend rounding. The observed default maximum edge difference was one.
Actual resize tests covered 800 x 600, 600 x 900 and 1024 x 432.
Inspect local comparison.png, views.png, corner.png and edge.png in
build/phase4/ after diagnostic sheet generation. The executable writes PPM
readbacks only. Physical high-DPI and minimize/restore testing remains pending.

Release smoke tests measure GL_TIME_ELAPSED with the same initial camera
at 1280 x 720, rotating order, 30 warm-ups and 180 measured frames per mode.
Queries are collected after submission. No swaps occur inside the benchmark.
The local Radeon run yielded these GPU milliseconds, excluding presentation.

| Mode | Median | P10 | P90 |
| --- | ---: | ---: | ---: |
| Classic (0) | 0.64104 | 0.62848 | 0.77603 |
| Refined (1) | 0.66218 | 0.64968 | 0.79936 |
| Hidden (2) | 0.49710 | 0.49244 | 0.51100 |

Timings depend on hardware and load. They do not measure CPU time or FPS.

Test missing scene.vert, concrete.png, mirror.vert and mirror.frag in isolated
directories under build/phase4:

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
helpers and smoke checks. shaders/ contains the scene and mirror GLSL programs. assets/textures/
contains the generated PNGs. tools/ and tests/ contain the generator and
failure tests. CMake presets and .vscode/ define independent local builds.

- Phase 0: Project Initialization.
- Phase 1: 3D Scene and Camera.
- Phase 2: Framebuffer Implementation.
- Phase 3: Rear View Rendering.
- Phase 4: Mirror Refinement and Validation (current).
- Phase 5: Final Submission.
