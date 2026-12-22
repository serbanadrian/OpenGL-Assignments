# Third-party notices

This coursework combines independently licensed materials. No single license
is asserted over the project, third-party textures, sample code or libraries.
The two archives are prepared for local academic review.

## Tutorial and texture provenance

The lighting example and emission exercise follow **Joey de Vries**,
[LearnOpenGL, Lighting maps](https://learnopengl.com/Lighting/Lighting-maps).
The [reference fragment shader](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/src/2.lighting/4.4.lighting_maps_exercise4/4.4.lighting_maps.fs)
adds emission. This implementation adds mode selection, a stationary mask,
time-dependent scrolling and fading, and framebuffer tests. LearnOpenGL
[licenses sample code](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/LICENSE.md)
under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) or later
unless stated otherwise. Retain the credit and change description and respect
the noncommercial restriction for covered sample code.

Original asset files are unchanged. All three are from
`JoeyDeVries/LearnOpenGL` revision `a545a703f95893258d16dbe32f5ccbb6400fd213`.

| Original file | Use | Credit |
| --- | --- | --- |
| [container2.png](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/resources/textures/container2.png) | 512 x 512 diffuse | Joey de Vries, LearnOpenGL |
| [container2_specular.png](https://github.com/JoeyDeVries/LearnOpenGL/blob/a545a703f95893258d16dbe32f5ccbb6400fd213/resources/textures/container2_specular.png) | 500 x 500 specular and material coverage | Joey de Vries, LearnOpenGL |
| [matrix.jpg](https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/a545a703f95893258d16dbe32f5ccbb6400fd213/resources/textures/matrix.jpg) | 512 x 512 RGB emission | **creativesam**, credited in the exercise |

Copyright notice for LearnOpenGL materials: Joey de Vries, [LearnOpenGL](https://learnopengl.com/).
The [site's general terms](https://learnopengl.com/About) specify
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) or later for images
and video. The rendered evidence maps the textures onto geometry, varies
lighting and emission, and includes labeled comparisons and crops.

**Unresolved third-party rights.** The exercise credits creativesam for the
Matrix image. An independent creator-specific license or grant for its
redistribution could not be verified. The general site terms alone do not
settle this question. Before distributing either archive or publishing the
media, confirm permission with the rights holder or obtain instructor guidance
on the permitted private submission route. If needed, obtain approval to
substitute a cleared asset and regenerate the evidence. No substitution was made.

Matrix SHA-256: `31DAE8975C7FF9F31F1368ED5650871616793E3A1B9A419A2B1BAC33BC391F84`.

## Libraries and runtime

CMake downloads the pinned source archives and checks SHA-256. The source ZIP
does not vendor those libraries. The portable ZIP includes the applicable texts
in its licenses directory. Retain these notices with binary copies.

| Component | Origin and terms |
| --- | --- |
| GLFW 3.4 | [zlib/libpng license](https://github.com/glfw/glfw/blob/3.4/LICENSE.md), Marcus Geelnard and Camilla Loewy. Preserve the notice, acknowledge origin and mark source alterations. |
| GLAD 0.1.36 | [David Herberth, MIT and Khronos notices](https://github.com/Dav1dde/glad/blob/v0.1.36/LICENSE). Generated locally from bundled registry data. Includes Khronos gl.xml (Apache 2.0) and khrplatform.h notices. |
| GLM 1.0.1 | [G-Truc Creation](https://github.com/g-truc/glm/blob/1.0.1/copying.txt), MIT option. |
| stb_image 2.34 | [Sean Barrett and contributors](https://github.com/nothings/stb/blob/21866938dc8288aec83f31bb02e655a0d3847cd7/LICENSE), MIT option. |
| GCC 16.2.0 libgcc and libstdc++ | [GPLv3](https://www.gnu.org/licenses/gpl-3.0.html) with the [GCC Runtime Library Exception 3.1](https://www.gnu.org/licenses/gcc-exception-3.1.html). The portable target uses ordinary GCC compilation and static runtime linking. The exception covers eligible combinations with independent modules subject to their own terms. |
| MinGW-w64 runtime and winpthreads | Installed UCRT64 CRT notices and winpthreads permission notices, including mingw-w64 and Lockless Inc., accompany the portable executable. |

No compiler, Windows system DLL, GPU driver or separately shipped GCC DLL is
included. The static runtime choice does not clear unrelated texture rights.
