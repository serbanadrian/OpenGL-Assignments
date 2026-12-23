# Assignment 06 - Rear View Mirror

> Using framebuffers, create a mirror that displays the back of the scene, similar to a car's rear view mirror. The mirror should be placed at the top of the main window. (1p)

This C++17 university graphics assignment renders a warehouse from two
directions. The large view looks down the aisle. The top-center mirror
shows the red stack on the left and blue crate on the right behind the
camera. It starts visible, horizontally inverted and in Refined style.

![Refined mirror above the warehouse aisle](docs/screenshots/01-refined-mirror.png)

[60-second demonstration](docs/videos/assignment-06-demonstration.mp4) ·
[Animated preview](docs/videos/rear-view-mirror-preview.gif) ·
[Validation](docs/VALIDATION.md) ·
[Third-party notices](docs/THIRD_PARTY_NOTICES.md)

## Run the portable package

Extract the entire Win64 ZIP and double-click Launch.cmd. Keep shaders/
and assets/ alongside the executable. Launch.cmd --preview-rear shows
the unflipped rear framebuffer. The package needs Windows x64, Universal
CRT and a desktop OpenGL 3.3 Core driver. No compiler is needed.

## Build from source

Use Windows x64 with an OpenGL 3.3 Core driver, CMake 3.24 or newer,
Ninja and MSYS2 UCRT64 GCC/G++, Python 3 and GDB. The presets expect
C:/msys64/ucrt64/bin and set Python UTF-8 mode. Make CMake and Git
available to the shell. Git is optional for extracted sources.

For a repository checkout run these commands once. For the source ZIP,
extract it and open the Assignment-06-RearViewMirror directory directly.

~~~sh
git clone https://github.com/serbanadrian/OpenGL-Assignments.git
cd OpenGL-Assignments/Assignment-06-RearViewMirror
~~~

Run all commands from this assignment directory so relative shader and
texture paths resolve. The first configuration requires internet access to
GitHub. CMake downloads upstream ZIPs into build/downloads, verifies SHA-256
on download and through FetchContent, and compiles locally. GLSL 330 Core
shaders use GLFW 3.4, GLAD 0.1.36 (reproducible OpenGL 3.3 Core loader),
GLM 1.0.1 and stb_image 2.34 at revision
21866938dc8288aec83f31bb02e655a0d3847cd7. CMakeLists.txt pins the hashes.

### PowerShell

~~~powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
.\build\debug\rear_view_mirror.exe
.\build\release\rear_view_mirror.exe
.\build\release\rear_view_mirror.exe --preview-rear
~~~

### Git Bash

~~~bash
export PATH="/c/msys64/ucrt64/bin:$PATH"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
./build/debug/rear_view_mirror.exe
./build/release/rear_view_mirror.exe
./build/release/rear_view_mirror.exe --preview-rear
~~~

Close each interactive run with Escape. To reproduce the separate Win64
executable, set PYTHONUTF8 to 1 in the current shell using
`$env:PYTHONUTF8 = "1"` in PowerShell or `export PYTHONUTF8=1` in Bash.
Then run the following in either shell.

~~~sh
cmake --preset release -B build/portable -DCMAKE_EXE_LINKER_FLAGS=-static
cmake --build build/portable
~~~

### Tests and debugging

Run these commands in either shell. A graphical desktop, writable build/
and an initial drawable of at least 640 x 240 are required. The smoke test
changes window size, saves PPMs under build/phase4 and exits. Release also
measures GPU work. Each negative test script checks four isolated failures.

~~~sh
./build/debug/rear_view_mirror.exe --smoke-test
./build/release/rear_view_mirror.exe --smoke-test
cmake -DPRESET=debug -P tests/MissingResources.cmake
cmake -DPRESET=release -P tests/MissingResources.cmake
gdb --args ./build/debug/rear_view_mirror.exe --smoke-test
~~~

In GDB enter `break Mirror::draw`, `run`, `disable 1` and `continue`.
In VS Code open the assignment folder directly with the Microsoft C/C++
extension. Ctrl+Shift+B builds Debug. Select Assignment 06 - Rear View
Mirror (GDB) and press F5. The local launcher sets the working directory,
runtime PATH and Debug build task. Run Task also offers Build Release.

## Controls

| Key | Action |
| --- | --- |
| W / S, A / D | Move forward / backward, strafe left / right |
| Mouse | Look around |
| Wheel | Zoom the forward camera only (20 to 75 degrees) |
| R | Reset position, orientation and forward FOV |
| M | Hide or restore the complete mirror |
| F | Toggle horizontal inversion |
| B | Switch between Refined and Classic |
| Escape | Close |

Mirror settings last until exit and survive camera reset. B and F work
while hidden. Diagnostic preview ignores M, F and B and shows blue on
the left. It uses a centered aspect-preserving framebuffer blit.

## How the frame is drawn

~~~text
1. Rear camera -> custom FBO -> RGB8 texture + D24 renderbuffer
2. Forward camera -> default framebuffer back buffer
3. Rear texture -> screen-space quad over the forward scene
4. Swap window buffers
~~~

The camera starts at (0, 1.6, 0) looking along -Z at 45 degrees. The rear
view reverses forward and retains local up without mutating the camera.
Both views use the same Phong-lit scene, with clipping planes 0.1 and 80.
The fixed 640 x 240 rear target uses a 35 degree vertical FOV, linear
filtering and clamped edges. Only texture sampling reverses U.

Classic draws a rectangle. Refined adds a dark gradient, upper highlight
and rim. A rounded-box distance in pixels and a one-pixel smoothstep
transition give circular antialiased corners. Straight-alpha blending
preserves the scene beyond the housing. The overlay disables depth tests
and writes, then restores the full viewport and depth state.

For drawable pixels W by H, n = min(floor(W/20), floor(H/10)). The image
is 8n by 3n with a centered outer top gap of max(1, floor(H/45)). For
image height h the Refined wall is floor((h+9)/19) clamped to 1..32 and
the inner radius is floor((h+7)/14) clamped to 1..min(48,floor(h/2)).
Add the wall to obtain the outer radius. At 1280 x 720 the 512 x 192 image
sits inside a 532 x 212 housing 16 pixels below the top.

Hidden frames draw only the forward scene. Showing the mirror refreshes
the rear target before sampling it. Minimized windows wait for events and
reset movement timing. Very small windows skip the overlay when n is zero.
The camera has no collision detection and can leave the warehouse.

## Visual evidence

[Refined](docs/screenshots/01-refined-mirror.png) ·
[Classic](docs/screenshots/02-classic-mirror.png) ·
[Inversion off](docs/screenshots/03-horizontal-inversion.png) ·
[Hidden](docs/screenshots/04-mirror-hidden.png) ·
[Raw preview](docs/screenshots/05-rear-framebuffer-preview.png) ·
[Rotated camera](docs/screenshots/06-alternate-camera-perspective.png) ·
[Wide layout](docs/screenshots/07-responsive-layout.png) ·
[Housing detail, 2x crop](docs/screenshots/08-mirror-housing-detail.png)

The GIF and captioned MP4 use scripted poses rendered by the Release
pipeline. Captions describe the sequence. They are separate from the UI.

## Validation and six-phase history

| Phase | Result |
| --- | --- |
| 0 - Project initialization | Accepted and merged, 10/10 manual PASS |
| 1 - 3D scene and camera | Accepted and merged, 22/22 manual PASS |
| 2 - Framebuffer implementation | Accepted and merged, 24/24 manual PASS |
| 3 - Rear view rendering | Accepted and merged, 33/33 manual PASS |
| 4 - Mirror refinement and validation | Accepted and merged, 39/39 manual PASS |
| 5 - Final submission | Completed and accepted, 20/20 manual PASS |

All six phases are complete and accepted. The user confirmed **148/148 manual checks passed**,
with zero failures and zero pending. See the [20 Phase 5 checks](docs/VALIDATION.md#user-performed-acceptance).

Fresh-clone Debug
and Release builds, smoke tests and negative tests passed. Release GPU
medians were 0.64290 ms Classic, 0.66552 ms Refined and 0.49690 ms hidden.
These are local GPU measurements. Driver precision, timing and high-DPI
behavior can vary. See [validation details](docs/VALIDATION.md) for limits.
