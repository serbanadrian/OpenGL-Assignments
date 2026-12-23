# Third-party notices

Both packages include the following upstream notices in [licenses](licenses/).
The source project fetches the pinned libraries at configure time. The Win64
executable incorporates compiled library and runtime code.

| Component | Use and terms |
| --- | --- |
| GLFW 3.4 | Window and input support, [zlib/libpng license](licenses/GLFW.txt) |
| GLM 1.0.1 | Header-only mathematics, [MIT option](licenses/GLM.txt) |
| GLAD 0.1.36 | [MIT generator and upstream specification notices](licenses/GLAD.txt), generated OpenGL 3.3 Core loader |
| Khronos | Bundled gl.xml registry (2013–2020 The Khronos Group Inc., [Apache 2.0](licenses/Apache-2.0.txt)) used for generation and [khrplatform.h notice](licenses/Khronos.txt) |
| GCC 16.2.0 libgcc and libstdc++ | [GPLv3](licenses/GCC-GPL3.txt) with the [GCC Runtime Library Exception 3.1](licenses/GCC-Exception.txt) |
| MinGW-w64 UCRT64 | [CRT terms](licenses/MinGW.txt), [runtime notices](licenses/MinGW-runtime.txt) and [winpthreads](licenses/winpthreads.txt) |

The Windows system libraries, graphics driver, Media Foundation codecs,
GDI/GDI+ and system fonts remain on the host. The packages distribute no
encoder, font files, Python interpreter or build toolchain.

The cube and pip patterns are procedural. No external models or textures
are required. The screenshots and video come from the application's OpenGL
renderer. The video utility composites captions after readback. These
notices cover third-party components only.
