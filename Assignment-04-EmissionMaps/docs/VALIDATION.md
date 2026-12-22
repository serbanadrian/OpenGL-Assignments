# Assignment 04 · Validation and submission record

## Scope and evidence

The tested program is commit `04b06c119930fec220c27da446992fd01c8de928`
on main, including the masking implementation `854c716`. The submission
branch started clean at that commit. The source archive adds documentation
and media without changing application code, assets, dependencies or tests.

The original handout and instructor video were unavailable in the checkout.
The supplied assignment description establishes the exercise requirements.
The wood-only appearance is based on the student's description of the reference.
The choice of masking algorithm, timings, controls and tests is a design decision.

| Requirement and basis | Exercise | Implementation | Check | Evidence | Result |
| --- | --- | --- | --- | --- | --- |
| Add emission to lighting maps · explicit | 4.1 | shaders/lighting.frag, src/main.cpp | Static vs baseline and external-light-off RGB | [02](screenshots/02-static-emission.png), [06](screenshots/06-isolated-emission.png) | Pass |
| Vertical scroll · explicit | 4.2 | emissionColor, include/Animation.hpp | Projected samples and scroll-only frames | [04](screenshots/04-animated-half.png), [video](videos/assignment-04-demonstration.mp4) | Pass |
| Time-dependent fade · explicit | 4.2 | emissionColor | Cosine at quarter-second intervals | [03](screenshots/03-animated-full.png), [05](screenshots/05-animated-zero.png) | Pass |
| Wood-only emission · reference appearance | Both | Stationary specular lookup | Independent face regions, masked vs unmasked | [07](screenshots/07-mask-comparison.png) | Pass in tested views |
| Source and visual evidence · supplied deliverables | Both | Assignment source, docs | Build, media decode, inspection | [Preview](videos/animated-emission-preview.gif) and seven PNGs | Prepared |
| Camera, mode selection, M, Space and R · enhancements | Both | src/main.cpp, include/Camera.hpp, include/Animation.hpp | State tests and student acceptance | [Baseline](screenshots/01-lighting-baseline.png), manual record below | Pass |
| Automated validation · enhancement | Both | include/SmokeTest.hpp, tests/MissingEmission.cmake | Positive and negative exit codes | Measurements below | Pass |

## Environment and clean build

Windows x64, MSYS2 UCRT64 GCC/G++ 16.2.0, GDB 18.1, CMake 4.5.2,
Ninja 1.13.2, Python 3.14.11 and Git 2.55.0.windows.2. VS Code 1.151.0
and Microsoft C/C++ 1.35.6 were present. The renderer reported AMD Radeon(TM)
Graphics, ATI Technologies Inc., OpenGL 3.3.0 Core Profile Context
25.10.36.11.260811 and GLSL 4.60. All four shader sources target GLSL 330 Core.

Run the [README commands](../README.md) from a PowerShell session with CMake
available. The fresh clone used the following equivalent absolute destination:

~~~powershell
$clone = Join-Path $env:TEMP 'OpenGL Phase5 04b06c1'
git clone --branch main --single-branch https://github.com/serbanadrian/OpenGL-Assignments.git "$clone"
Set-Location "$clone/Assignment-04-EmissionMaps"
git rev-parse HEAD
git status -sb
~~~

The remote clone succeeded and matched the full revision above. The working
tree was clean, the three texture files were tracked and build/ was absent.
No caches, libraries, generated code, reference frames or objects were copied
into the clean build. Debug downloaded the four pinned archives. Release used
the same verified downloads and compiled its own objects. CMake checks SHA-256
both on download and during FetchContent extraction. Dependencies are GLFW 3.4,
GLAD 0.1.36, GLM 1.0.1 and stb_image 2.34 at stb revision
`21866938dc8288aec83f31bb02e655a0d3847cd7`. Upstream CMake compatibility
warnings did not stop configuration.

| Independent clean checkout test | Debug | Release |
| --- | --- | --- |
| Configure / compile and link | 0 / 0, 31 steps | 0 / 0, 31 steps |
| Context, shader compile/link, textures, depth-tested draws and readback | Exit 0 | Exit 0 |
| Clock, mask, additive light, GL errors through cleanup | Passed | Passed |
| Missing matrix.jpg, child / test script | 1 / 0 | 1 / 0 |

The isolated negative test copied only shaders and the two PNG textures.
Both processes reported `Texture load failed: assets/textures/matrix.jpg: can't fopen`.
The parent test checked that message and the nonzero application exit.

### Code review

The context request and profile check require OpenGL 3.3 Core or newer. The
VAO maps position, normal and UV at 0, 1 and 2. Both draws reuse 36 vertices.
World positions, inverse-transpose normals, lamp and camera use consistent
coordinates. The shader loader reports file, compilation, link and uniform errors.
The three texture units, image orientation, filtering and repeat wrapping match
the shader. The clock updates before key transitions and is bounded to one cycle.
Projection uses the framebuffer aspect ratio and skips zero-sized frames.
GPU objects are scoped inside the live context. The tests check GL errors
through cleanup without measuring driver memory leaks. No submission-blocking
source defect was identified. The UCRT64 installation path is configurable
through presets and launch settings. No absolute repository path is required.

## Numerical results

The following values agreed across Debug and Release. The tests compare
8-bit channels before buffer swap. Both draws passed sample queries. The
fixed view contained 71,013 container, 5,402 lamp and 845,185 background pixels.

### Self-contained tests

The measured maximum unmasked static additive error was 1 level. Zero intensity,
restored baseline, lamp and background errors were zero. The maximum combined
animated, isolated scroll and fade error was 2 levels, within the accepted
tolerance of 2. The test accounts for RGB8 clamping. Zero external lighting
retained the letters and eliminated ordinary container lighting. The lamp
marker remains white in this diagnostic.

| Seconds | Intensity | Unmasked pixels brighter than baseline | Masked wood interior brighter | Metal interior suppressed | Metal residual max |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0.8 | 30,179 | 29,860 | 46 | 0 |
| 1 | 0.4 | 25,342 | 20,100 | 4,771 | 0 |
| 2 | 0 | 0 | 0 | 0 | 0 |
| 3 | 0.4 | 25,337 | 20,192 | 4,711 | 0 |
| 4 | 0.8 | 30,179 | 29,860 | 46 | 0 |

Counts use changes above 8 levels. Masked t=0 matched static exactly.
The t=2 frame matched conventional lighting exactly. The four-second cycle
returned to within one level. The two half-intensity unmasked frames differed
by more than 8 green levels at 30,601 pixels. For 7,290 projected samples,
the expected +0.25 V shift had mean green error 7.6594 versus 26.9283 for
the nearest alternative. The front-face letters moved down. At two seconds,
turning off fading preserved 23,281 lit wood pixels while suppressing 6,356
metal pixels. Clock checks covered inactive modes, paused and running resets,
resuming, large elapsed values and different frame sequences. Mask checks
covered default ON, inactive M, sharing between modes and time retention.

The independent region test unprojects depth from the unlit baseline onto
cube faces. Distances from the closest edge are in 512px diffuse texels.

| Region | Samples | Result |
| --- | ---: | --- |
| Metal interior, below 40 | 20,690 | Max deviation from baseline 0 |
| Metal boundary, 40 to below 42 | 935 | Max residual emission 0 |
| Wood boundary, 42 to below 44 | 934 | Static attenuation over 2 levels at 153 pixels, max 62 |
| Wood interior, 44 and above | 48,454 | Max deviation from unmasked 0 |

The narrow wood edge lost up to 108 levels in scroll-only diagnostics.
These measurements describe the fixed test view. They cannot establish
behavior at every distance. No separate interior bolts were identifiable.

### Historical RGB regression

On a clean checkout the seven ignored PPM references are absent. Those
comparisons were reported unavailable and the independent tests passed.
Only afterward were the original Phase 3 baseline and static PPMs and the
five Phase 4 unmasked animation PPMs copied into matching temporary build
subfolders. Both configurations reran with maximum error **0 for all seven**.
The masked baseline also matched exactly. These checks require the original
resolution and a compatible renderer. No new frame was used as historical
ground truth. Earlier development evidence was preserved in the working repo.

## Execution and packaging

PowerShell ran both presets outside VS Code. Git Bash ran Release with the
README PATH and --smoke-test, exit 0. Launching the executable from the
repository root without changing directory returned 1 and named
shaders/lighting.vert. Both VS Code launch configurations select the assignment
folder. The original historical Git Bash issue has no confirmed cause.

Standalone GDB stopped at main and exited normally after --smoke-test.
It warned about the optional libstdc++ Python auto-loader. No security setting
was changed. A VS Code launch check in the temporary clone stopped at Workspace
Trust (Restricted Mode). The student reported successful VS Code debugging in an earlier
phase and confirmed direct execution again during final acceptance.

Object inspection with objdump -p found libgcc_s_seh-1.dll and libstdc++-6.dll
on the normal executable and libwinpthread-1.dll transitively. Windows supplies
KERNEL32, USER32, GDI32, SHELL32 and api-ms-win-crt-* contracts. A working
OpenGL driver is also required. GLFW, GLAD and stb_image have no separate DLL
requirement here. GLM is header-only.

The optional x64 package was built in the external clone with:

~~~powershell
cmake --preset release -B build/portable -DCMAKE_EXE_LINKER_FLAGS=-static
$env:PYTHONUTF8 = '1'
cmake --build build/portable
objdump -p build/portable/emission_maps.exe
~~~

Its import table showed only Windows libraries. The ZIP includes the
executable, launcher, assets, shaders, instructions and notices. No Windows
or GCC DLLs were copied. Launch.cmd sets the application directory. After
extraction, launching from another directory with process PATH restricted to
Windows and System32 passed --smoke-test (0). This verifies one machine.
The static build uses the same source as the normal Release build.

## Visual evidence method

Release produced 1280 x 720 RGB framebuffer captures with a fixed camera.
For the video only, a temporary clone of the test exporter sampled 120 times
per cycle at i/30 seconds with masking on and off. The production renderer
and shaders were unchanged. The exporter was restored and Release rebuilt.
Screenshots 01-06 encode original frames. Screenshot 07 pairs labeled crops
at one second. Images 02/03 and 01/05 coincide by design.

The 800 x 450 GIF uses a native-size crop, 60 frames over 4 seconds and
palette quantization. The captioned silent MP4 uses H.264 at 1280 x 720,
30 fps. A decoder read all 1,800 frames over 60 seconds. Selected decoded
frames, GIF samples and all seven screenshots were visually inspected.

| Time | Video segment |
| --- | --- |
| 0-5 s | Assignment title |
| 5-12 s | Conventional lighting |
| 12-20 s | Static masked emission |
| 20-36 s | Four animated cycles |
| 36-44 s | Mask OFF and ON, synchronized crops |
| 44-52 s | Isolated emission diagnostic at one second |
| 52-60 s | Animated result |

This is a deterministic demonstration. For an optional live recording,
launch Release, start window capture, show 1, 2 and 3, reset with R, pause
near one second, toggle M twice, look around, resume and stop recording.

## Manual acceptance

**Phase 5 is technically complete and accepted.** The student performed
the 18 final checks below and confirmed all passed. These results are
separate from the automated rendering and packaging tests above. The
72 earlier passes are historical and were counted once.

| Phase | Manual checks passed |
| --- | ---: |
| 2 | 12/12 |
| 3 | 14/14 |
| 4 | 21/21 |
| 4.1 | 25/25 |
| 5 | 18/18 |
| **Cumulative** | **90/90 PASS** |

### Phase 5 student-confirmed results

- [x] 1. Fresh-clone instructions were clear.
- [x] 2. The Release executable launched outside VS Code.
- [x] 3. Startup selected Mode 3 with Mask ON.
- [x] 4. Mode 1 displayed conventional lighting.
- [x] 5. Mode 2 displayed static emission.
- [x] 6. Mode 3 displayed animated emission.
- [x] 7. Metallic frames remained free of emission.
- [x] 8. Vertical scrolling and fading worked correctly.
- [x] 9. M toggled material masking.
- [x] 10. Pause, resume and reset worked.
- [x] 11. Camera controls worked.
- [x] 12. The application closed normally.
- [x] 13. The screenshots accurately represented the application.
- [x] 14. The animated GIF played correctly.
- [x] 15. The MP4 played correctly and accurately presented both exercises.
- [x] 16. The README instructions were clear and correct.
- [x] 17. The source ZIP contained the required submission materials.
- [x] 18. The extracted Win64 package launched successfully through Launch.cmd.

The student reviewed the source ZIP before this acceptance record was added.
The regenerated ZIP updates only README.md and docs/VALIDATION.md.
The Win64 archive and media are unchanged. Technical acceptance does not
resolve the [Matrix texture redistribution permission](THIRD_PARTY_NOTICES.md).
