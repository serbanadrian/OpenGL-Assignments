# OpenGL Emission Maps

Exercise 4.1 adds static emission to the accepted Phase 2
[Lighting Maps](https://learnopengl.com/Lighting/Lighting-maps) scene.
Press **1** for the Phong baseline or **2** for static emission (the default).
The window title identifies the mode. Switching preserves the camera, lamp
and container. Exercise 4.2 is pending.

## Static emission

The fragment shader adds emission after lighting:
`finalColor = ambient + diffuse + specular + emission`.
Mode 1 uses zero emission. Mode 2 samples material.emission on unit 2 with
the same UVs as the other textures and scales RGB by material.emissionIntensity.
Change emissionIntensity in src/main.cpp (default 0.8) and rebuild to adjust
brightness. This leaves the underlying wood visible between the letters.

The [reference shader](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/src/2.lighting/4.4.lighting_maps_exercise4/4.4.lighting_maps.fs)
adds RGB directly without a specular mask. The map's own black border limits
the pattern. Black contributes zero, though JPEG compression and filtering can
leave small residuals. External light and surface color never scale emission.
This is surface color only, with no light cast on neighbors, bloom or HDR.
The display buffer clamps bright sums. The texture stays fixed in UV space.

## Scene and lighting

src/Cube.cpp generates six faces with two triangles each. Both draws reuse
the same VAO and VBO. Texture coordinates start at the lower left, so stb_image
flips image rows during decoding. All three maps use repeat wrapping and trilinear
minification. The default light is at (1.2, 1, 1.6) and shininess is 32.

- shaders/lighting.vert transforms positions into world space and normals with
  the inverse transpose of the model's linear part. It passes UVs through.
- shaders/lighting.frag computes Phong lighting in world space. With diffuse
  color D (unit 0), specular mask S (unit 1), unit normal N, directions L to
  the light and V to the viewer, and R = reflect(-L, N), the result is
  `ambient * D + diffuse * D * max(dot(N,L),0) + specular * S * pow(max(dot(V,R),0),shininess)`.
  The last term is zero when the face points away from the light.
- shaders/light.vert and shaders/light.frag draw the small solid lamp.
  All shaders use GLSL 330 Core. src/Shader.cpp loads, compiles and links them.

## Texture credits

Container images copyright Joey de Vries, [LearnOpenGL](https://learnopengl.com/Lighting/Lighting-maps).
The [author's image terms](https://learnopengl.com/About) specify
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The repository's
[code sample license](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/LICENSE.md)
covers code separately. The following PNGs are stored unchanged in assets/textures/.

- [container2.png](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/resources/textures/container2.png) (512 x 512 diffuse)
- [container2_specular.png](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/resources/textures/container2_specular.png) (500 x 500 specular)

The [Lighting Maps exercise](https://learnopengl.com/Lighting/Lighting-maps)
credits **creativesam** for [matrix.jpg](https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/a545a703f95893258d16dbe32f5ccbb6400fd213/resources/textures/matrix.jpg).
LearnOpenGL publishes the general image terms above. A separate creator-specific
license for this third-party image was not confirmed.

- Unmodified 512 x 512 RGB JPEG, 3 channels, unit 2.
- All three textures use revision `a545a703f95893258d16dbe32f5ccbb6400fd213`.
- JPEG SHA-256 `31DAE8975C7FF9F31F1368ED5650871616793E3A1B9A419A2B1BAC33BC391F84`.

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

Run from the assignment folder so shaders/ and assets/ resolve correctly.
Both VS Code launch configurations already use this working directory.
Omit --smoke-test to run either executable interactively.

## Automated validation

The smoke test checks context, both programs, all three textures, samples
for both draws and GL errors through cleanup. Six fixed-view frames cover
baseline, static, unlit baseline, isolated emission, zero intensity and
restored baseline. In the unlit baseline the black container, white lamp and
gray background define pixel regions for this scene. At least 1% of the frame
must be container, half its pixels lit and 1% of its pixels brighter by more
than 8 levels in at least one channel with emission. The lamp and background,
zero intensity and restored baseline must match within 2 levels per RGB channel.
The same tolerance allows rounding when comparing static RGB to the clamped
sum of baseline and isolated emission. Exit 0 indicates success.

Each run overwrites baseline.ppm, static.ppm and isolated.ppm under build/phase3.
To check that a missing JPEG produces the expected error and exit 1, run:

~~~powershell
cmake -DPRESET=debug -P tests/MissingEmission.cmake
cmake -DPRESET=release -P tests/MissingEmission.cmake
~~~

Each test creates an isolated folder under build/phase3 with shaders and PNGs only.

## Controls and visual acceptance

Start in Mode 2. Verify green letters on the front and shaded faces. Switch
between 1 and 2 without moving. Only the lettering should change in the scene.
Check the title and one log per transition, including when holding a key.
Move around in Mode 2 and verify the letters stay attached and do not animate.

1. In Mode 1, check for a wood container with a metal frame near the center,
   a smaller white lamp above and to the right, and a dark gray background.
   The front should be brighter than the left face.
2. Use W/S to move forward/back and A/D to strafe. Move the captured mouse
   to look around. Check that the faces occlude correctly, the boards remain
   aligned and the light and container stay fixed in world space.
3. Move around the lit face. Highlights should shift across the metal trim
   with the viewpoint while the wood remains comparatively matte.
4. Scroll to adjust the field of view (15-75 degrees). Resize, minimize and
   restore the window. Check that proportions remain correct. Escape exits.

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
  is compiled once in src/stb_image.cpp for texture loading.
