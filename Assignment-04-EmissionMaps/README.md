# OpenGL Emission Maps

Phase 2 implements the [LearnOpenGL Lighting Maps](https://learnopengl.com/Lighting/Lighting-maps)
baseline. The container and white lamp are stationary. Static emission (4.1)
and scrolling and fading (4.2) are pending.

## Scene and lighting

src/Cube.cpp generates six faces with two triangles each. Both draws reuse
the same VAO and VBO. Texture coordinates start at the lower left, so stb_image
flips the PNG rows during decoding. Both maps use repeat wrapping and trilinear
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

Original images copyright Joey de Vries, [LearnOpenGL](https://learnopengl.com/Lighting/Lighting-maps).
The [author's image terms](https://learnopengl.com/About) specify
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The repository's
[code sample license](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/LICENSE.md)
covers code separately. The following PNGs are stored unchanged in assets/textures/.

- [container2.png](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/resources/textures/container2.png) (512 x 512 diffuse)
- [container2_specular.png](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/resources/textures/container2_specular.png) (500 x 500 specular)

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

The one-frame test checks the core context, compiles and links both programs,
decodes both textures, draws the shared mesh with depth testing and checks GL
errors through scene cleanup. Each draw must pass samples. At least 1% of the
back buffer must differ from the corner background. Exit 0 means these checks
passed. The test cannot judge texture placement or highlight quality.

## Controls and visual acceptance

1. At launch, check for a wood container with a metal frame near the center,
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
