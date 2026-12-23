#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
constexpr char title[] = "OpenGL - Assignment 03 - Rotating Dice";
constexpr float red = 0.18f, green = 0.28f, blue = 0.28f;
bool glfwFailed = false;

bool checkGL(const char* stage)
{
    bool ok = true;
    for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError()) {
        std::cerr << stage << " OpenGL error " << error << '\n';
        ok = false;
    }
    return ok;
}

bool checkFrame(int width, int height)
{
    GLint viewport[4]{};
    glGetIntegerv(GL_VIEWPORT, viewport);
    unsigned char pixel[4]{};
    glReadBuffer(GL_BACK);
    glReadPixels(width / 2, height / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    std::cout << "Drawable " << width << 'x' << height << ", viewport "
              << viewport[2] << 'x' << viewport[3] << ", RGB "
              << int(pixel[0]) << ' ' << int(pixel[1]) << ' ' << int(pixel[2]) << '\n';
    if (!checkGL("Readback")) return false;
    if (viewport[0] || viewport[1] || viewport[2] != width || viewport[3] != height ||
        !glIsEnabled(GL_DEPTH_TEST) || std::abs(pixel[0] - red * 255) > 1 ||
        std::abs(pixel[1] - green * 255) > 1 || std::abs(pixel[2] - blue * 255) > 1) {
        std::cerr << "Unexpected viewport, depth state or clear color.\n";
        return false;
    }
    return true;
}

bool run(GLFWwindow* window, bool smoke)
{
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "GLAD could not load OpenGL.\n";
        return false;
    }
    GLint profile = 0;
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    std::cout << "Vendor: " << glGetString(GL_VENDOR)
              << "\nRenderer: " << glGetString(GL_RENDERER)
              << "\nOpenGL: " << glGetString(GL_VERSION)
              << "\nGLSL: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
    if (!GLAD_GL_VERSION_3_3 || !(profile & GL_CONTEXT_CORE_PROFILE_BIT)) {
        std::cerr << "OpenGL 3.3 or later with a core profile is required.\n";
        return false;
    }

    glfwSwapInterval(1);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
            glfwSetWindowShouldClose(w, GLFW_TRUE);
    });
    glEnable(GL_DEPTH_TEST);
    glClearColor(red, green, blue, 1.0f);
    if (glfwFailed || !checkGL("Initialization")) return false;

    while (!glfwWindowShouldClose(window) && !glfwFailed) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0 || glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
            if (smoke) {
                std::cerr << "No drawable framebuffer for smoke test.\n";
                return false;
            }
            glfwWaitEvents();
            continue;
        }
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (smoke && !checkFrame(width, height)) return false;
        glfwSwapBuffers(window);
        if (!checkGL("Presentation") || glfwFailed) return false;
        if (smoke) return true;
        glfwPollEvents();
    }
    return !smoke && !glfwFailed;
}
} // namespace

int main(int argc, char** argv)
{
    const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    if (argc > 1 && !smoke) {
        std::cerr << "Usage: rotating_dice [--smoke-test]\n";
        return EXIT_FAILURE;
    }
    glfwSetErrorCallback([](int code, const char* message) {
        glfwFailed = true;
        std::cerr << "GLFW error " << code << ": " << message << '\n';
    });
    if (!glfwInit()) return EXIT_FAILURE;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(1280, 720, title, nullptr, nullptr);
    const bool ok = window && run(window, smoke);
    if (window) glfwDestroyWindow(window);
    glfwTerminate();
    if (!ok || glfwFailed) return EXIT_FAILURE;
    if (smoke) std::cout << "Smoke test passed. Frame presented and GLFW shut down.\n";
    return EXIT_SUCCESS;
}
