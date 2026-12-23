# Assignment 06 validation record

## Scope and reproducibility

The accepted application baseline is
`2b2b377f72ea4f7837b96bf549b8a4a236e52b1e`. HEAD, main and origin/main
agreed at inspection. The submission branch began clean. Only documentation
and evidence are added to the accepted project. The upstream GLM and GLAD
CMake compatibility notices are deprecation warnings. Neither preset failed.

A fresh local Git clone of main using --no-local was created outside the
working repository in a temporary directory with spaces. HEAD was checked
before building. No build tree, binary, dependency cache or historical
readback was copied. The [build and test commands](../README.md) ran from
the assignment root. Initial downloads need GitHub connectivity.

| Environment | Observed |
| --- | --- |
| Host | Windows x64, MSYS2 UCRT64, GCC/G++ 16.2.0 Rev7 |
| Build | CMake 4.5.2, Ninja 1.13.2, C++17 |
| Vendor and GPU | ATI Technologies Inc., AMD Radeon(TM) Graphics |
| Context | OpenGL 3.3.0 Core Profile Context 25.10.36.11.260811 |
| Shader language | Driver GLSL 4.60, project shaders 330 Core |
| Startup | 1280 x 720 drawable, 640 x 240 rear framebuffer |

CMake checks TLS, EXPECTED_HASH and FetchContent URL_HASH. The four
downloaded files were also hashed separately and matched the pins.

| Archive | SHA-256 |
| --- | --- |
| GLFW 3.4 | A133DDC3D3C66143EBA9035621DB8E0BCF34DBA1EE9514A9E23E96AFD39FD57A |
| GLM 1.0.1 | 09C5716296787E1F7FCB87B1CBDBF26814EC1288ED6259CCD30D5D9795809FA5 |
| GLAD v0.1.36 | 3B407840E2C3AB7896486FE7D2F0324F83F01F943B1B723E79AE4E775E63322B |
| stb 21866938dc8288aec83f31bb02e655a0d3847cd7 | 29989D2654989C2212BBECFE689C36F54A77B383D02FDF647C90EA6C1EBCA396 |

Both 512 x 512 textures regenerated identically from the isolated generator
with seed 6031. See [component and artwork notices](THIRD_PARTY_NOTICES.md).

## Fresh-clone execution

| Check | Debug | Release |
| --- | --- | --- |
| Configure, compile and link | 0 | 0 |
| Full smoke test | 0 | 0 |
| Isolated negative test script | 0 | 0 |
| Normal launch and automated window close | 0 | 0 |
| Diagnostic preview and automated window close | 0 | 0 |

PowerShell ran both presets outside VS Code. Git Bash also ran the Release
smoke test successfully. GDB stopped at Mirror::draw in src/Mirror.cpp
line 57 with a 1280 x 720 drawable and continued to normal exit. The
existing libstdc++ Python auto-load restriction caused a warning. Security
settings were unchanged. VS Code task, executable, debugger and cwd values
were reviewed. Interactive F5 and physical input were not retested here.

## Automated results and acceptance thresholds

These tests generate their own references. Optional historical checks
below ran only after the clean builds and tests completed.

- Scene frames require geometry on more than half the pixels and RGB range
  above 60. At least 50 of 81 projected samples must meet the color check
  and expected depth within 0.35 scene units. More than 10% of front/rear
  pixels must differ by over 15 in a channel. Reset and non-mutating rear
  view passed. The native blue-left, red-right and floor probes scored
  81, 81 and 72 of 81. All 153600 native depth pixels contained geometry.
- Actual texture and renderbuffer types, RGB8 and D24 storage, dimensions,
  read/draw selection, viewport and GL_FRAMEBUFFER_COMPLETE were checked.
  Three cycles drew 320 x 120, 1280 x 720, 513 x 197 and 640 x 240.
  Zero, negative and over-limit dimensions were rejected without replacing
  valid attachments. Old handles were checked after resize and destruction.
- Identical 1280 x 720 rear renders on the window and custom target differed
  at 1082 pixels (0.117405%), maximum channel error 71 and mean 0.0136241.
  The historical Phase 2 shutter seam observation reproduced. The limit
  is one channel level except at the projected seam where 80 is allowed,
  at most 1% changed and mean below 0.05. Depth differed by 5.96046e-08,
  within one D24 step. The raw preview bar check and sampling error
  1.82097 (limit below 5) passed.
- Classic native resolution requires zero differences for both orientations.
  Both passed. CPU bilinear comparison allows one level when scaled.
  At 512 x 192 both orientations had maximum 1, mean 0.0312636 and
  8325 differing pixels (8.46863%). Red, blue and lower floor each
  scored 81/81 in both orientations. Depth and outside pixels matched
  exactly. The overlay remained visible with forced depth rejection.
- Camera translation, yaw and pitch changed 92359, 119460 and 100890
  native rear pixels respectively, and 59969, 76485 and 65029 Classic
  pixels. Each exceeded the 10% criterion at a channel delta above 15.
  Zoom and reset reproduced the original rear image exactly.
- Refined validation compares shifted Classic content and an independent
  CPU distance and blend model. At startup 98080 opaque pixels, 808816
  outside pixels and 428 transparent corner pixels matched exactly.
  The 14028 housing pixels had maximum 1 and mean 0.002614. Inner and
  outer transition bands covered 88 and 160 samples with maximum error 1
  and means 0.068182 and 0.025 for default inversion. The limits are zero
  for transparent corners, outside and depth, one for image and body and
  two for combined filtering and blending. Intermediate coverage was
  detected on both edges. F preserved housing pixels.
- Actual drawable tests passed at 1280 x 720, 800 x 600, 600 x 900 and
  1024 x 432. Additional layout tests covered 1920 x 1080, 2560 x 1080,
  32 x 18, 1 x 1 and zero dimensions. No physical high-DPI test is claimed.
- The initial visible frame ran rear, forward and overlay once each.
  Six hidden frames ran six forward draws only. The first restored frame
  ran all three passes and exactly matched a separate newly allocated FBO
  after movement, yaw, pitch and hidden F/B changes. Twenty hide/show
  cycles ran 20 rear, 40 forward and 20 overlay passes with stable IDs.
  Two diagnostic frames ran two rear draws and two blits, unaffected by
  mirror controls. Empty drawables ran no passes. Key repeats, reset,
  mirror resource deletion and final GL error checks passed.
- Removing scene.vert, concrete.png, mirror.vert or mirror.frag from
  separate test copies produced exit 1 and the expected filename for
  each preset. No accepted resource was removed.
- After independent validation, 12 fresh outputs exactly matched ignored
  Phase 4 readbacks from the development checkout. These included Classic, both
  Refined orientations, hidden, native, preview, yaw, alternate,
  forward, first restored and Refined reset/rotation views. Historical
  captures are unnecessary for the included tests.

## Release GPU measurements

The accepted benchmark uses GL_TIME_ELAPSED, 30 warm-up frames and 180
measured frames per mode with rotating order and delayed query retrieval.
The same camera and 1280 x 720 drawable are used throughout. Swap interval
is 1 in the application, but the measured loop performs no swaps.

| Mode | Phase 4 median ms | Fresh P10 ms | Fresh median ms | Fresh P90 ms |
| --- | ---: | ---: | ---: | ---: |
| Classic | 0.64104 | 0.62984 | 0.64290 | 0.81776 |
| Refined | 0.66218 | 0.65204 | 0.66552 | 0.81699 |
| Hidden | 0.49710 | 0.49312 | 0.49690 | 0.51176 |

Phase 4 measured a 24.9% median reduction from Refined to hidden. The
fresh run measured approximately 25.3%. These GPU intervals depend on
hardware, driver, thermal conditions and load. They do not predict FPS
or CPU time. Pass counts are the primary optimization evidence.

## Distribution and visual evidence

The source ZIP has a single project root. Extract it into an empty folder
and follow the README from that root. Use the external ARTIFACTS.csv for
the final ZIP and media hashes. Archives exclude development readbacks,
download caches and temporary capture programs.

The separate static build used the Release preset and -static. The first
direct build stopped during generation. Repeating with process-local
PYTHONUTF8=1, as in the presets, succeeded. objdump showed only GDI32,
KERNEL32, SHELL32, USER32 and Windows UCRT API sets. No runtime DLLs are
included. The extracted Launch.cmd passed normal, preview and smoke runs
from a different directory with PATH limited to System32 and Windows.
All 40 portable PPMs exactly matched Release. This checks one computer,
not every Windows installation or driver. GPU exhaustion was not forced.

Eight lossless PNGs use Release smoke-test readbacks. Number 08 is a 2x
crop. An external temporary harness linked the accepted Release objects
and used the same renderFrame helper. A looping 120-frame GIF samples a
scripted camera cycle at 800 x 450 with 6/7 centisecond delays over 8 s.
The 1280 x 720 silent H.264 MP4 uses Windows Media Foundation, 30 fps,
1800 frames and 60 s. All frames decoded. Representative frames and the
eight screenshots were inspected. No physical key presses are claimed.

| Seconds | Scripted sequence |
| --- | --- |
| 0-6 | Initial Refined view |
| 6-18 | Camera translation |
| 18-28 | Yaw and pitch |
| 28-36 | Horizontal inversion comparison |
| 36-46 | Hidden movement, restoration and return |
| 46-54 | Classic and Refined |
| 54-60 | Raw preview and final Refined view |

## User-performed acceptance

Phases 0 through 4 were accepted and merged with 10/10, 22/22, 24/24,
33/33 and 39/39 PASS respectively. All six phases are complete and accepted.

The user explicitly confirmed **20/20 PASS** for Phase 5. The cumulative
manual result is **148/148 PASS** with zero failures and zero pending.
The checklist below records the user's confirmation separately from the
automated measurements above.

- [x] PASS - 1. Fresh-clone Debug build succeeds.
- [x] PASS - 2. Fresh-clone Release build succeeds.
- [x] PASS - 3. Complete automated regression tests pass.
- [x] PASS - 4. Negative resource tests pass.
- [x] PASS - 5. Standard Release application launches correctly.
- [x] PASS - 6. Portable archive extracts successfully.
- [x] PASS - 7. Portable launcher starts the application correctly.
- [x] PASS - 8. Portable application displays the Refined mirror correctly.
- [x] PASS - 9. Portable application controls remain functional.
- [x] PASS - 10. Portable diagnostic rear preview works.
- [x] PASS - 11. Final screenshots are visually coherent.
- [x] PASS - 12. Final screenshots demonstrate the intended features.
- [x] PASS - 13. Animated GIF plays correctly.
- [x] PASS - 14. Demonstration MP4 plays correctly.
- [x] PASS - 15. Demonstration video accurately presents the application's functionality.
- [x] PASS - 16. README is complete and readable.
- [x] PASS - 17. Validation documentation and third-party notices are complete.
- [x] PASS - 18. Source archive extracts successfully.
- [x] PASS - 19. Extracted source archive contains all required project files.
- [x] PASS - 20. Archive names, contents and integrity checks are correct.
