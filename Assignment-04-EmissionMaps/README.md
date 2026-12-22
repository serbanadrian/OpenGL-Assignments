# Assignment 04 · Lighting Maps and Emission Maps

This Game Development master's assignment extends the [LearnOpenGL Lighting Maps example](https://learnopengl.com/Lighting/Lighting-maps).
A single C++17 application compares conventional lighting, static emission
and animated emission on the same container. It starts in **Mode 3, Mask ON**.

**Phase 5 is technically complete and accepted.** The student confirmed
18/18 final manual checks and 90/90 across all phases. The
[acceptance record](docs/VALIDATION.md#manual-acceptance) separates these
results from automated validation. Redistribution permission for the Matrix
texture remains unresolved.

![One four-second cycle of masked emission, cropped from the Release framebuffer](docs/videos/animated-emission-preview.gif)

[Watch the 60-second demonstration](docs/videos/assignment-04-demonstration.mp4) · [Validation and requirements](docs/VALIDATION.md) · [Credits and license notes](docs/THIRD_PARTY_NOTICES.md)

The silent H.264 video uses deterministic Release frames with captions.
The preview is a four-second, 15 fps crop. Neither records keyboard input.

## Exercises

**4.1 · Static emission.** Press 1 to inspect conventional Phong lighting, then
2 to add green letters. Their brightness is independent of the external light.
The material emits visible color without illuminating nearby objects.

**4.2 · Animated emission.** Press 3 to scroll the letters downward and fade
them smoothly. The wood, metallic frame and lamp stay fixed. Press Space near
one second and toggle M to see how the stationary mask protects the metal.

### Framebuffer evidence

| Frame | What to compare |
| --- | --- |
| [01 · Lighting baseline](docs/screenshots/01-lighting-baseline.png) | Wood and metal under conventional lighting |
| [02 · Static emission](docs/screenshots/02-static-emission.png) | Exercise 4.1 at constant intensity 0.8 |
| [03 · Animated, 0 s](docs/screenshots/03-animated-full.png) | Full intensity, identical to 02 |
| [04 · Animated, 1 s](docs/screenshots/04-animated-half.png) | Quarter-texture displacement and intensity 0.4 |
| [05 · Animated, 2 s](docs/screenshots/05-animated-zero.png) | Zero emission, identical to 01 |
| [06 · Isolated emission](docs/screenshots/06-isolated-emission.png) | Diagnostic at 1 s with the three Phong terms disabled |
| [07 · Mask comparison](docs/screenshots/07-mask-comparison.png) | Labeled crops of the same view at 1 s |

![Emission on the metal rails with masking disabled and restricted to wood with masking enabled](docs/screenshots/07-mask-comparison.png)

## Rendering

OpenGL 3.3 Core and GLSL 330 Core render a 36-vertex cube and a smaller lamp
from one VAO and VBO. The vertex shader transforms positions into world space
and normals by the inverse transpose. The fragment shader uses unit 0 for
diffuse color, unit 1 for specular reflectivity and unit 2 for emission.

~~~text
P = ambient + diffuse + specular
static C   = P + emissionTexture(uv) * 0.8 * mask(uv)
animatedUV = (u, v + 0.25 * t)
intensity(t) = 0.8 * (0.5 + 0.5 * cos(2 * pi * t / 4))
animated C = P + emissionTexture(animatedUV) * intensity(t) * mask(uv)
~~~

The ambient and Lambert terms use diffuse color. The viewer-dependent
reflection term uses the specular map and shininess 32. Emission is added
after these terms. Only its texture coordinates move. Increasing sampled V
moves the visible pattern down the front face. GL_REPEAT wraps it once every
four seconds. The cosine reaches zero at two seconds and returns smoothly
to full intensity at four. The double-precision clock wraps at four seconds
and advances only while Mode 3 is running. Camera motion uses a separate delta.

### Why the frame stays dark

The instructor reference shows letters confined to wood. The masking method
is an implementation choice. The wood interior of this specular map has red
value 0 and the darkest frame texel is 12/255. Simple inversion would let
about 95% of the emission through at that texel. The shader instead uses:

~~~glsl
float reflectivity = textureLod(material.specular, texCoord, 0.0).r;
coverage = 1.0 - smoothstep(0.0, 12.0 / 255.0, reflectivity);
~~~

Original UVs keep coverage aligned with the material. Level zero avoids
spreading the thin boundary through mip averaging. Conventional specular
lighting keeps its normal filtering. M sets coverage to one when disabled.
The cutoff is specific to these assets. Linear filtering attenuates a narrow
wood-side edge and distant edges may alias. Bright sums can clamp in RGB8.

## Build and run on Windows x64

Use Git, CMake 3.24+, MSYS2 UCRT64 GCC/G++, Ninja, Python 3 and a driver with
OpenGL 3.3 Core support. The presets assume `C:/msys64/ucrt64/bin`. For another
installation update CMakePresets.json and the applicable .vscode/launch.json.
CMake needs HTTPS access to codeload.github.com on first configure. It checks
SHA-256 for GLFW 3.4, GLAD 0.1.36, GLM 1.0.1 and stb_image 2.34.
The presets enable UTF-8 for generation from GLAD's bundled registry.

### PowerShell

From a parent directory, clone and enter the assignment. To reproduce the
tested source revision exactly, use the commit recorded in [VALIDATION.md](docs/VALIDATION.md).

~~~powershell
git clone --branch main --single-branch https://github.com/serbanadrian/OpenGL-Assignments.git "OpenGL Phase5 04b06c1"
Set-Location ".\OpenGL Phase5 04b06c1\Assignment-04-EmissionMaps"
~~~

**From the source ZIP**, extract the folder and open PowerShell inside
`Assignment-04-EmissionMaps`. Start here for either workflow:

~~~powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake --preset debug
cmake --build --preset debug
cmake --preset release
cmake --build --preset release
.\build\debug\emission_maps.exe
.\build\release\emission_maps.exe
~~~

Close one interactive run with Escape before starting the next. Run from
the folder containing shaders/ and assets/. Starting the executable while
the working directory is the repository root fails resource lookup.

### Git Bash

From the repository root with CMake on PATH:

~~~bash
cd Assignment-04-EmissionMaps
export PATH="/c/msys64/ucrt64/bin:$PATH"
cmake --preset release
cmake --build --preset release
./build/release/emission_maps.exe --smoke-test
./build/release/emission_maps.exe
~~~

Both PATH examples affect only the current shell. Standard builds need
libgcc_s_seh-1.dll, libstdc++-6.dll and libwinpthread-1.dll from UCRT64.
For the separate Windows package, extract all files and use Launch.cmd.
That executable statically links the compiler runtimes.

### VS Code and controls

Open the repository or assignment folder. With Microsoft C/C++ and GDB,
Ctrl+Shift+B builds Debug and F5 launches the Assignment 04 GDB configuration
in a trusted workspace. Run Task also provides a Release build.

| Key | Action |
| --- | --- |
| 1 / 2 / 3 | Lighting baseline / static emission / animated emission |
| M | Toggle masking in Modes 2 and 3. Both retain the same state. |
| Space | Pause or resume Mode 3 |
| R | Reset Mode 3 to full intensity without changing pause state |
| W A S D | Move forward, left, backward and right |
| Mouse / wheel | Look around / adjust field of view |
| Escape | Close |

## Automated validation

From the assignment folder with the same PATH:

~~~powershell
.\build\debug\emission_maps.exe --smoke-test
.\build\release\emission_maps.exe --smoke-test
cmake -DPRESET=debug -P tests/MissingEmission.cmake
cmake -DPRESET=release -P tests/MissingEmission.cmake
~~~

Success returns 0. The negative test expects the child process to exit 1
with a missing matrix.jpg diagnostic. A graphical desktop and writable build/
directory are required. Historical files are optional. A fresh checkout reports
unavailable references and runs the independent checks. The smoke test writes
PPMs under build/phase4_1. Preserve existing local evidence before rerunning.

## Project guide

- **src/** and **include/** contain the application, camera, clock, resource
  management and deterministic framebuffer tests.
- **shaders/** contains the container and lamp shader pairs.
- **assets/textures/** contains the original three textures.
- **tests/** contains the isolated missing-texture check.
- **docs/** contains the evidence, validation and attribution.
- **CMakeLists.txt**, **CMakePresets.json** and **.vscode/** define builds and debugging.

## References

The assignment follows Joey de Vries' [LearnOpenGL Lighting Maps](https://learnopengl.com/Lighting/Lighting-maps).
The exercise credits creativesam for the Matrix image. Its separate redistribution
terms remain unconfirmed. See [Third-party notices](docs/THIRD_PARTY_NOTICES.md)
before sharing the assets or rendered evidence.
