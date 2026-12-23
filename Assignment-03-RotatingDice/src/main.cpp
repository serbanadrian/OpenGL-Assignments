#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "Dice.hpp"
#include "SmokeTest.hpp"
#include <exception>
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
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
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

bool present(GLFWwindow* window, bool smoke, const Dice& dice, const Shader& shader,
             DiceController& controller)
{
    double previous = 0;
    bool firstFrame = true;
    auto held = [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    while (!glfwWindowShouldClose(window) && !glfwFailed) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0 || glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
            if (smoke) {
                std::cerr << "No drawable framebuffer for smoke test.\n";
                return false;
            }
            firstFrame = true;
            glfwWaitEvents();
            continue;
        }
        if (smoke) {
            validateDice(window, dice, shader);
            glfwGetFramebufferSize(window, &width, &height);
            if (width <= 0 || height <= 0) return false;
        }
        const double now = glfwGetTime();
        controller.update(firstFrame ? 0.0 : now - previous,
                          {held(GLFW_KEY_UP), held(GLFW_KEY_DOWN),
                           held(GLFW_KEY_LEFT), held(GLFW_KEY_RIGHT)});
        previous = now;
        firstFrame = false;
        renderDice(dice, shader, presentation(width, height, controller), width, height);
        if (smoke && !checkFrame(width, height)) return false;
        glfwSwapBuffers(window);
        if (!checkGL("Presentation") || glfwFailed) return false;
        if (smoke) return true;
        glfwPollEvents();
    }
    return !smoke && !glfwFailed;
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
    DiceController controller;
    if (!smoke) {
        std::cout << "Space: pause/resume | Arrows: rotate | Wheel: zoom | R: reset | Esc: close"
                  << std::endl;
        glfwSetWindowUserPointer(window, &controller);
        glfwSetScrollCallback(window, [](GLFWwindow* w, double, double steps) {
            static_cast<DiceController*>(glfwGetWindowUserPointer(w))->zoom(steps);
        });
    }
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (action != GLFW_PRESS) return;
        if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        auto* state = static_cast<DiceController*>(glfwGetWindowUserPointer(w));
        if (!state) return;
        if (key == GLFW_KEY_SPACE) state->toggle();
        if (key == GLFW_KEY_R) state->reset();
    });
    glEnable(GL_DEPTH_TEST);
    glClearColor(red, green, blue, 1.0f);
    if (glfwFailed || !checkGL("Initialization")) return false;

    glEnable(GL_CULL_FACE);
    bool ok = false;
    GLuint vao = 0, vbo = 0;
    try {
        Dice dice;
        vao = dice.arrayId();
        vbo = dice.bufferId();
        Shader shader("shaders/dice.vert", "shaders/dice.frag");
        ok = present(window, smoke, dice, shader, controller);
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\nRun from Assignment-03-RotatingDice.\n";
    }
    glfwSetScrollCallback(window, nullptr);
    glfwSetKeyCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
    if (smoke && (glIsVertexArray(vao) || glIsBuffer(vbo))) {
        std::cerr << "Geometry cleanup failed.\n";
        return false;
    }
    return checkGL("Cleanup") && ok;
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
