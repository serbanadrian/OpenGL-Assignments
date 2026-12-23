# Third-party notices and asset provenance

These notices apply to the listed components. No new license is granted for
the student's original work. Texts are included in the adjacent licenses
directory in both distributions, with line endings and trailing whitespace
normalized for the repository.

## Graphics components

| Component and source | Use and terms |
| --- | --- |
| [GLFW 3.4](https://github.com/glfw/glfw/tree/3.4) | Window, context and input. Static library. [zlib/libpng notice](licenses/GLFW.txt), Marcus Geelnard and Camilla Löwy. |
| [GLAD 0.1.36](https://github.com/Dav1dde/glad/tree/v0.1.36) | Generated OpenGL 3.3 core C loader. [MIT and bundled specification notices](licenses/GLAD.txt), David Herberth and Khronos. |
| [GLM 1.0.1](https://github.com/g-truc/glm/tree/1.0.1) | Header-only mathematics. MIT option in the [dual license](licenses/GLM.txt), G-Truc Creation. |
| [stb_image 2.34](https://github.com/nothings/stb/tree/21866938dc8288aec83f31bb02e655a0d3847cd7) | PNG decoding compiled into the application. MIT option in [stb notices](licenses/stb.txt), Sean Barrett. |

GLAD generates the loader reproducibly from the bundled gl.xml registry
(Copyright 2013-2020 The Khronos Group Inc., [Apache 2.0](licenses/Apache-2.0.txt)).
The generated [loader header notice](licenses/GLAD-generated.txt) records
the generator options. The generated KHR/khrplatform.h contains a separate
[Khronos permission notice](licenses/Khronos.txt). The ZIP files do not
redistribute the dependency download cache or the generator itself.

## Windows runtime

The Win64 executable uses ordinary GCC 16.2.0 UCRT64 compilation and static
linking. GCC runtime code, including libgcc and libstdc++, is covered by
[GPLv3](licenses/GPL-3.0.txt) with the [GCC Runtime Library Exception
3.1](licenses/GCC-exception.txt). Its additional permission applies to
eligible compilation processes combining runtime code with independent
modules, subject to the independent modules' licenses. No compiler or
modified compiler runtime is distributed.

The installed MinGW-w64 distribution provides [binary runtime
notices](licenses/MinGW-runtime.txt), [project notices](licenses/MinGW.txt),
[CRT terms](licenses/CRT.txt) and [winpthreads notices](licenses/winpthreads.txt).
These include component-specific permissions and exceptions. They accompany
the executable conservatively, without assuming every archive member was linked.
Windows system libraries, UCRT API sets and the hardware OpenGL driver are
provided by the host. No DLL, video codec or media creation tool is bundled.

## Original artwork and media

The two 512 x 512 RGB textures, crate.png and concrete.png, were produced
by the project's tools/generate_textures.py using the Python standard
library with seed 6031. No downloaded texture artwork is used. Isolated
regeneration reproduced both accepted files byte for byte. The warehouse
is built from programmatic geometry. Screenshots, GIF and silent video
come from this renderer. The MP4 captions are editorial labels added after
readback, not in-game UI. No external soundtrack or font files are shipped.
