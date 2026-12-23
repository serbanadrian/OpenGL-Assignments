# Assignment 03 validation

Assignment 03 is complete, validated and ready for LMS submission.
The technical results below record the earlier validation runs. The final
manual checklist records the user's separate confirmation.

## Environment and reproducibility

Windows x64, MSYS2 UCRT64 GCC/G++ 16.2.0, GDB 18.1, Ninja 1.13.2,
CMake 4.5.2, Python 3.14.11 and Git 2.55.0.windows.2.
ATI Technologies Inc., AMD Radeon(TM) Graphics, OpenGL 3.3.0 Core Profile
Context 25.10.36.11.260811, GLSL 4.60 reported, shaders target 330 Core.

The initial clean feature branch, main and origin/main all pointed to
`468799a90cbce5266a0da09018e2c4f71a2ca415`. A separate local
`git clone --no-local --branch main` into a temporary path with spaces
tested this accepted commit alone. Neither preset used copied build or
download caches. Both generated Ninja files and CMake caches were checked
for references to the original checkout.

First configuration needs internet access to GitHub. CMake verifies the
ZIPs during download and extraction. Independent SHA-256 checks matched
the [CMake pins](CMakeLists.txt).

| Component | SHA-256 |
| --- | --- |
| GLFW 3.4 | A133DDC3D3C66143EBA9035621DB8E0BCF34DBA1EE9514A9E23E96AFD39FD57A |
| GLM 1.0.1 | 09C5716296787E1F7FCB87B1CBDBF26814EC1288ED6259CCD30D5D9795809FA5 |
| GLAD 0.1.36 | 3B407840E2C3AB7896486FE7D2F0324F83F01F943B1B723E79AE4E775E63322B |

GLM and GLAD emit old CMake policy deprecation warnings. PowerShell initially
stopped on redirected warning output. Repeating with native exit-code checks
succeeded. No application or threshold changes were needed.

## Automated regression

Run the [README commands](README.md) from a graphical desktop. Each row
covers Debug and Release. Exit codes are per configuration. Each negative
script removes one shader at a time in isolation, checks the path diagnostic
and expects the application to return 1 for both cases.

| Location | Configure / build | Smoke | Missing vertex / fragment / script | PPM matches |
| --- | --- | --- | --- | --- |
| Before Phase 3 edits | 0 / 0 | 0 | 1 / 1 / 0 | 61 stored per preset |
| Fresh baseline clone | 0 / 0 | 0 | 1 / 1 / 0 | 61/61 each |
| Final working tree | 0 / 0 | 0 | 1 / 1 / 0 | 61/61 each |

Local ignored `build/phase3/baseline/{debug,release}/` holds 10 Phase 1
and 51 Phase 2 RGB readbacks per configuration. Both baseline manifests
(`build/phase3/baseline-*.sha256`) and both sets of clone and final
manifests had SHA-256
`53EB4D1DCA2B9632A7C9FFDAA4CD76E19B8D288DCF6AF04E4392A8768FC68C5E`.
All ten older Phase 1 captures saved during Phase 2 also matched in each preset.
Exact identity applies to this machine and driver only.

### Deterministic controller tests

- At 30, 60 and 144 simulated fps, 16 s ended at X 48°, Y −82°.
  Maximum circular error was 3.411 × 10⁻¹² degrees or less. After three
  hours the error was 3.47903 × 10⁻¹⁰ degrees and determinant 1.
- Irregular steps, invalid intervals, angle wrapping, simultaneous and
  opposing arrows, pause/resume, reset, wheel bounds and a mathematical
  1 × 1000 projection passed. A stall advances at most 0.1 s.

### OpenGL framebuffer tests

- Uploaded VBO had 36 vertices, 12 outward triangles, six IDs and four
  UV corners per face. All 21 pips passed independent mask, centroid,
  diameter, antialiasing and seam checks. Equivalent radii were
  45.5424–45.6087 px on 480 px faces. Core red ≤ 5, body red ≥ 172,
  seam difference ≤ 1 and at least 128 transition samples per face.
- Default and opposite presentations passed Phong, depth and occlusion
  checks. The default occupied 45,248 pixels, 33.89% of drawable height.
  Actual 800 × 600 and 600 × 900 resizes yielded 33.83% and 33.89%.
  Background RGB was 46, 71, 71.
- Eight animation samples from 0 to 16 s covered all faces with normal Z
  at least 0.4. Paused RGB and depth were exact, resume changed the image,
  both resets matched and close zoom returned exactly after resizing.
- 36 zoom views covered three requests, three poses and four drawable
  sizes including 300 × 900. At the initial pose the near request of 6.5
  temporarily became 13.318 in that narrow window. The request survives
  resizing. Presentation, VAO/VBO deletion checks, GL error checks and
  GLFW shutdown passed.

### Windows messages and debugger

Fresh-clone Debug received synthetic Space, Up, Right, R, Space and wheel
messages. The harness verified minimized and restored window state,
requested a portrait resize and exited via Escape (0). Release closed
normally via WM_CLOSE (0). This verifies event handling and termination.
Controller and framebuffer assertions above test the resulting behaviors
separately. No physical input was used in these automated runs.

GDB stopped in DiceController::update at line 8 during Debug smoke and
continued to normal exit (0). Its safe-path policy declined the optional
libstdc++ Python helper. No policy was changed.

## Media inspection

All six [screenshots](media/screenshots/) were visually inspected. These are
lossless framebuffer pixels with no resampling. Sheets read left to right.

| PNG | Dimensions | Bytes | Observation |
| --- | --- | ---: | --- |
| 01-default-presentation | 1280 × 720 | 10,654 | Faces 1, 2, 3 visible |
| 02-alternate-orientation | 1280 × 720 | 13,127 | Opposite 4, 5, 6 visible |
| 03-all-six-faces | 1680 × 1120 | 52,277 | Face-on counts 1 through 6 |
| 04-animated-orientations | 1600 × 800 | 64,870 | 0, 0.5, 1, 2, 4, 8, 12, 16 s |
| 05-zoom-comparison | 1620 × 540 | 25,521 | Near, default, far with clear margins |
| 06-responsive-framing | 1402 × 900 | 20,812 | Landscape and portrait preserve proportions |

[MP4](media/demonstration.mp4) uses Windows Media Foundation and production
OpenGL with scripted 1/30 s steps. Captions are composited after readback.
This is a deterministic demonstration without live input or audio. A header
order error in the first utility compile was corrected before capture.
The final file is 2,022,894 bytes. Its 600 H.264 samples average 807,853
bits/s from MP4 sample sizes, below the suggested range despite a 1.9 Mbps
target. Higher settings produced little change. Encoder output may vary.

The inspector decoded 600/600 frames at 1280 × 720, 30/1 fps, 20.000 s,
with timestamp and foreground checks and no black frames. Twelve samples
spanning frames 0–599 showed readable captions, distinct pips, all six
faces and no apparent clipping, stretching or distracting compression.
Automatic rotation runs 0–8 s, pause 8–10, manual X then Y 10–13,
zoom in/out 13–17, reset 17–18 and resumed rotation 18–20.

## Packages and isolation

Win64 Release used the existing preset with a separate build directory.

~~~powershell
$env:PYTHONUTF8 = '1'
cmake --preset release -B build/portable -DCMAKE_EXE_LINKER_FLAGS=-static
cmake --build build/portable
objdump -p build/portable/rotating_dice.exe | Select-String 'DLL Name'
~~~

The 16-file Win64 ZIP passed CRC and SHA-256 checks. Imports were
GDI32, KERNEL32, SHELL32, USER32 and 12 Windows UCRT API sets. No toolchain
DLLs were required. Launch.cmd sets the working directory to the extracted
folder. From a different working directory with only System32 and Windows
on PATH, the extracted package in a path with spaces passed smoke (0),
matched all 61 Release captures and closed normally (0). Windows x64, UCRT
and an OpenGL 3.3 driver are required. No other machine was tested.

The 42-file Source ZIP was tested in a separate temporary directory with
spaces, starting without build directories or dependency caches. Fresh
downloads matched all three pins. Both presets configured, built and
passed smoke (0 each). Missing vertex and fragment tests returned 1 as
expected in both builds, with each test script returning 0. Both sets of
61 captures matched the baseline. The extracted utility compiled and
decoded all 600 frames. All six regenerated PNGs matched byte for byte.
Generated cache and Ninja files had no original checkout reference.

Both ZIPs used a single top-level folder and passed CRC, file comparison,
local link, path safety, duplicate and SHA-256 checks. Both contain the
two shaders, notices and ten license files. The Source ZIP includes project
VS Code settings and excludes binaries, caches and raw captures. It is
below both the preferred 15,000,000 and mandatory 20,000,000 byte limits.
Git isolation and whitespace checks passed.

The application, tests, shaders, build files and dependency pins are unchanged.
Assignments 04 and 06 and root VS Code settings are outside this submission.
Archive digests are external sidecars to avoid self-reference.

## Manual acceptance

User-confirmed manual acceptance totals **82/82 PASS**, with 0 failed and
0 pending. Phase 0 earned 10/10 PASS, Phase 1 22/22 PASS, Phase 2 30/30 PASS
and Phase 3 20/20 PASS.

The user confirmed all 20 Phase 3 checks below.

1. [x] Fresh-clone Debug configuration and build results are satisfactory.
2. [x] Fresh-clone Release configuration and build results are satisfactory.
3. [x] Final Debug application launches and renders correctly.
4. [x] Final Release application launches and renders correctly.
5. [x] Automatic rotation and six-face visibility remain correct.
6. [x] Pause, resume and manual rotation remain correct.
7. [x] Reset and zoom controls remain correct.
8. [x] Resize, minimize/restore and application exit remain correct.
9. [x] Final automated smoke and regression tests pass.
10. [x] Final negative resource tests pass.
11. [x] Final README is accurate and complete.
12. [x] VALIDATION.md accurately documents the test results.
13. [x] Third-party notices and license files are present.
14. [x] All six final screenshots are visually satisfactory.
15. [x] The demonstration video plays correctly and demonstrates the required functionality.
16. [x] The source archive contains the complete required project and media.
17. [x] The source archive is strictly below 20,000,000 bytes.
18. [x] The extracted source archive builds and passes validation.
19. [x] The extracted portable Windows package launches and passes validation.
20. [x] Final archive hashes, ZIP integrity and repository isolation checks are satisfactory.
