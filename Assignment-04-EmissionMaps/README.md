# OpenGL Emission Maps

Exercises 4.1 and 4.2 extend the [Lighting Maps](https://learnopengl.com/Lighting/Lighting-maps)
scene. The title shows the mode, animation state and mask state in emission modes.

| Key | Action |
| --- | --- |
| 1 | Phong baseline |
| 2 | Static emission at intensity 0.8 |
| 3 | Animated emission (startup mode) |
| M | Toggle the shared wood mask in Modes 2 and 3 (on by default) |
| Space | Pause or resume in Mode 3 |
| R | Reset to full emission at time zero in Mode 3, preserving pause state |

## Emission material masking

The instructor reference shows letters on the wood while the metal frame
retains ordinary lighting. The algorithm is our implementation choice.
Mode 1 ignores M. In Modes 2 and 3 a press toggles the mask without changing
the camera, clock or pause state. Mask OFF reproduces the earlier exercises.

The diffuse image has a roughly 42/512-wide rim. On the aligned 500px specular
map the outer 41 texels on each side have red values of at least 12/255
(mean 98.06/255). Simple inversion would retain about 62% emission on average
there. The 416 x 416 wood interior is uniformly zero. The intervening one-texel
ring has intermediate values. No distinct interior metal fasteners could be
identified in this asset. The check covers all details within the frame.

Use the original UVs and the base specular level (unit 1) with linear filtering
so mip averaging cannot broaden the boundary. Phong sampling is unchanged.
For reflectivity s, coverage is 1 - smoothstep(0, 12/255, s) when enabled
and 1 otherwise. No extra texture is needed. The cutoff is asset-specific.
Some emission is attenuated along the first wood texels. Thin boundaries may
alias at extreme distances. Reassess the cutoff for any replacement texture.

## Animated emission

Only the emission sampler moves. For elapsed animation seconds t, the GLSL
fragment shader uses the following equivalent expressions:

```text
emissionUV = (u, v + 0.25 * t)
fade = 0.5 + 0.5 * cos(2 * pi * t / 4)
maskedEmission = texture(material.emission, emissionUV).rgb * 0.8 * fade * coverage
```

Increasing sampled V moves letters downward on the front face because surface
V increases upward. GL_REPEAT wraps the offset without cutting interpolated
UVs at a seam. The source image and its border scroll together. Diffuse and
specular UVs, mask UVs, the lamp and external light remain unchanged.

No separate instructor handout was present. LearnOpenGL explains self-emission
without prescribing animation timing. The Phase 4 defaults synchronize one
texture repeat with one smooth fade every four seconds. Intensity is 0.8,
0.4, 0, 0.4 and 0.8 at seconds 0 through 4.

Animation.hpp accumulates elapsed GLFW time in double precision only in running
Mode 3. It wraps every four seconds and sends a bounded phase to the shader.
Keep speed times period an integer if changing these synchronized defaults.
Key presses update the clock before transitions. Switching away freezes time
and preserves pause state. Camera movement uses its own frame delta.

## Static emission

The fragment shader adds emission after lighting:
`finalColor = ambient + diffuse + specular + maskedEmission`.
Mode 1 uses zero emission. Mode 2 samples material.emission on unit 2 with
the same UVs as the other textures and scales RGB by material.emissionIntensity and coverage.
Change emissionIntensity in src/main.cpp (default 0.8) and rebuild to adjust
brightness. This leaves the underlying wood visible between the letters.

The [reference shader](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/src/2.lighting/4.4.lighting_maps_exercise4/4.4.lighting_maps.fs)
describes the unmasked result. The map's own black border limits
the pattern. Black contributes zero, though JPEG compression and filtering can
leave small residuals. External light and surface color never scale emission.
This is surface color only, with no light cast on neighbors, bloom or HDR.
The display buffer clamps bright sums. In Mode 2 the texture stays fixed in UV space.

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

If present, build/phase3/baseline.ppm and static.ppm must match exactly.
Keep those local references at the original resolution on the same GPU.
Without them the test reports the missing comparison and runs all internal checks.

Additional frames at seconds 0 through 4 test the synchronized cycle, scrolling
with fade disabled, fading with zero speed and emission without external light.
The test checks the additive equation within two RGB levels and requires exact
lamp/background equality. It checks the cosine at quarter-second intervals.
On the front face, 7,290 projected samples compare the expected vertical shift
against no shift, reverse motion and horizontal drift of +/-0.03 UV. Expected
mean green error must be below 75% of the best alternative. Simulated clock
tests cover pauses, resets, inactive modes, frame rates and large elapsed times.

Phase 4.1 compares unmasked animation with build/phase4/animated-0.ppm through
animated-4.ppm when available. It repeats the baseline, static, animated,
scroll-only and unlit checks with masking. Depth unprojection locates each
cube pixel on a face independently of the shader mask. Distance from the
nearest face edge in diffuse texels defines metal (<40), metal boundary
[40,42), wood boundary [42,44) and wood interior (>=44). The test requires
exact interior RGB matches to baseline on metal and unmasked output on wood.
It reports edge losses separately, allows at most two levels on the metal
edge and checks additive bounds everywhere. Lit and suppressed counts use
a change greater than eight levels. State checks exercise M and mode changes.

Each run writes PPM captures under build/phase4_1. Names starting with
masked- use the new mask. The optional preview is masked. Set EMISSION_PREVIEW=1 in
the process environment to also write 48 frames at 12 fps for a four-second
preview. PNG encoding is separate. These are development checks only.
To check that a missing JPEG produces the expected error and exit 1, run:

~~~powershell
cmake -DPRESET=debug -P tests/MissingEmission.cmake
cmake -DPRESET=release -P tests/MissingEmission.cmake
~~~

Each test creates an isolated folder under build/phase4_1 with shaders and PNGs only.

## Phase 4.1 manual acceptance checklist

- [ ] 1. Launch in Mode 3 with Mask ON.
- [ ] 2. Check green letters on the wooden panels.
- [ ] 3. Inspect the metal frame for green spill.
- [ ] 4. Zoom in on metal details and any visible fasteners. Check for spill.
- [ ] 5. Check wood coverage for holes by comparing with M at a paused timestamp.
- [ ] 6. Observe the stationary material edge while letters scroll behind it.
- [ ] 7. Check the original four-second cosine fade.
- [ ] 8. Verify Mode 1 has ordinary lighting only.
- [ ] 9. Verify Mode 2 has static masked emission.
- [ ] 10. Verify Mode 3 has animated masked emission.
- [ ] 11. Press M in Mode 2 to disable masking.
- [ ] 12. Press M again to enable masking in Mode 2.
- [ ] 13. Pause near one second in Mode 3 and disable masking with M.
- [ ] 14. Press M again and verify both rails lose the letters.
- [ ] 15. Check that the letter positions and fade phase stay unchanged.
- [ ] 16. Confirm the animation remains paused.
- [ ] 17. Toggle OFF, switch through 1, 2 and 3 and verify OFF persists.
- [ ] 18. Press M in Mode 1 and verify the saved state is unchanged.
- [ ] 19. Test Space and R while running and paused.
- [ ] 20. Check the title in each mode and pause state.
- [ ] 21. Hold M and confirm one change and one log per press.
- [ ] 22. Check WASD and mouse rotation while paused and running.
- [ ] 23. Test scroll zoom and window resizing.
- [ ] 24. Verify constant lamp and background while toggling M.
- [ ] 25. Press Escape to close.

## Controls and visual acceptance

Start in Mode 3. Check for downward motion, a smooth fade to the baseline at
two seconds and a seamless return at four. Pause with Space and move the camera.
Press R while paused and compare with Mode 2. Return to 3, resume and reset
while running. Verify no jumps after switching away and back. Space and R
must be ignored in Modes 1 and 2. Check title, pause state and key repeats.

Select Mode 2. Verify green letters on the front and shaded faces. Switch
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
