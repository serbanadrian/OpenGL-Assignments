cmake_minimum_required(VERSION 3.24)
project(Assignment06RearViewMirror LANGUAGES C CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Use an out-of-source build with --preset debug or release")
endif()

find_package(OpenGL REQUIRED)
include(FetchContent)

# Share verified archives across presets while building each configuration separately.
function(fetch_source name repository revision hash)
    set(archive "${CMAKE_SOURCE_DIR}/build/downloads/${name}.zip")
    file(DOWNLOAD "https://codeload.github.com/${repository}/zip/${revision}"
         "${archive}" EXPECTED_HASH "SHA256=${hash}" TLS_VERIFY ON)
    FetchContent_Declare(${name} URL "${archive}" URL_HASH "SHA256=${hash}")
    FetchContent_MakeAvailable(${name})
    set(${name}_SOURCE_DIR "${${name}_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

set(GLFW_BUILD_DOCS OFF CACHE BOOL "")
set(GLFW_BUILD_TESTS OFF CACHE BOOL "")
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "")
set(GLFW_INSTALL OFF CACHE BOOL "")
fetch_source(glfw glfw/glfw 3.4 A133DDC3D3C66143EBA9035621DB8E0BCF34DBA1EE9514A9E23E96AFD39FD57A)

set(GLM_BUILD_LIBRARY OFF CACHE BOOL "")
fetch_source(glm g-truc/glm 1.0.1 09C5716296787E1F7FCB87B1CBDBF26814EC1288ED6259CCD30D5D9795809FA5)

# GLAD 0.1.36 declares a pre-3.5 policy version.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(GLAD_PROFILE core CACHE STRING "")
set(GLAD_API "gl=3.3" CACHE STRING "")
set(GLAD_REPRODUCIBLE ON CACHE BOOL "")
fetch_source(glad Dav1dde/glad v0.1.36 3B407840E2C3AB7896486FE7D2F0324F83F01F943B1B723E79AE4E775E63322B)
unset(CMAKE_POLICY_VERSION_MINIMUM)

fetch_source(stb nothings/stb 21866938dc8288aec83f31bb02e655a0d3847cd7 29989D2654989C2212BBECFE689C36F54A77B383D02FDF647C90EA6C1EBCA396)
add_library(stb_image STATIC src/stb_image.cpp)
target_include_directories(stb_image PUBLIC "${stb_SOURCE_DIR}")

add_executable(rear_view_mirror src/main.cpp src/Cube.cpp src/Shader.cpp src/Scene.cpp
    src/Framebuffer.cpp src/Mirror.cpp)
set_target_properties(rear_view_mirror stb_image PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
target_include_directories(rear_view_mirror PRIVATE include)
target_link_libraries(rear_view_mirror PRIVATE glfw glad glm::glm stb_image OpenGL::GL)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(rear_view_mirror PRIVATE -Wall -Wextra -Wpedantic)
endif()
