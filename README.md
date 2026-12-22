# OpenGL Assignments

Independent computer graphics assignments for a Game Development master's program.
Each assignment owns its CMake project, dependency versions, assets, shaders and
documentation. Configure and run from the assignment directory. The repository
root has no shared build step.

## Assignment 04 - Lighting Maps and Emission Maps

[Assignment 04](Assignment-04-EmissionMaps/README.md) renders a textured container
with Phong lighting, diffuse and specular maps, a visible lamp and a movable
camera. Exercises 4.1 and 4.2 are implemented. Press 1 for the baseline, 2 for
static emission or 3 for animated emission (default). Space pauses or resumes
the animation and R resets it in Mode 3. Emission is restricted to wood by
default. Press M in Mode 2 or 3 to compare with unmasked emission.

## Build and run

Follow the selected assignment's README for its prerequisites and presets.
For Assignment 04, use PowerShell from the repository root with CMake on PATH
and MSYS2 UCRT64 installed. The first configure downloads pinned sources.

~~~powershell
Set-Location .\Assignment-04-EmissionMaps
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake --preset debug
cmake --build --preset debug
.\build\debug\emission_maps.exe
~~~

Replace debug with release in all three commands for an optimized build.
Append --smoke-test to either executable to validate all three modes and exit.

## VS Code

Open this repository or the assignment folder. Ctrl+Shift+B runs
Assignment 04 - Build Debug. Use Run Task for Assignment 04 - Build Release.
With the Microsoft C/C++ extension, select Assignment 04 - Emission Maps (GDB)
and press F5. The debugger runs from the assignment folder so relative asset
paths work in either workspace. If UCRT64 lives elsewhere, adjust the assignment
presets and the launch.json for each workspace you use.
