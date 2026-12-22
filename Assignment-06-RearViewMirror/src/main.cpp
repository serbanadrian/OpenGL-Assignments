#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
constexpr char windowTitle[] = "OpenGL - Assignment 06 - Rear View Mirror";

void resizeFramebuffer(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

int run(GLFWwindow* window, bool smokeTest)
{
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "GLAD could not load OpenGL functions.\n";
        return EXIT_FAILURE;
    }

    std::cout << "OpenGL: " << glGetString(GL_VERSION)
              << "\nRenderer: " << glGetString(GL_RENDERER)
              << "\nVendor: " << glGetString(GL_VENDOR)
              << "\nGLSL: " << glGetString(GL_SHADING_LANGUAGE_VERSION)
              << std::endl;

    GLint profile = 0;
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    if (!GLAD_GL_VERSION_3_3 || !(profile & GL_CONTEXT_CORE_PROFILE_BIT)) {
        std::cerr << "OpenGL 3.3 or newer with a core profile is required.\n";
        return EXIT_FAILURE;
    }

    glfwSetFramebufferSizeCallback(window, resizeFramebuffer);
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    if (smokeTest && (width <= 0 || height <= 0)) {
        std::cerr << "The initial framebuffer has no drawable area.\n";
        return EXIT_FAILURE;
    }
    resizeFramebuffer(window, width, height);
    glfwSwapInterval(1);
    glClearColor(0.10f, 0.10f, 0.10f, 1.0f);

    while (!glfwWindowShouldClose(window)) {
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);
        glfwPollEvents();

        if (smokeTest) {
            const GLenum error = glGetError();
            if (error != GL_NO_ERROR) {
                std::cerr << "OpenGL error after first frame: 0x" << std::hex << error << '\n';
                return EXIT_FAILURE;
            }
            std::cout << "Smoke test passed: cleared and presented one frame ("
                      << width << " x " << height << ").\n";
            return EXIT_SUCCESS;
        }
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    }
    return smokeTest ? EXIT_FAILURE : EXIT_SUCCESS;
}
} // namespace

int main(int argc, char** argv)
{
    const bool smokeTest = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    if (argc > 1 && !smokeTest) {
        std::cerr << "Usage: rear_view_mirror [--smoke-test]\n";
        return EXIT_FAILURE;
    }

    glfwSetErrorCallback([](int code, const char* message) {
        std::cerr << "GLFW error " << code << ": " << message << '\n';
    });
    if (!glfwInit()) {
        std::cerr << "GLFW initialization failed.\n";
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(1280, 720, windowTitle, nullptr, nullptr);
    if (!window) {
        std::cerr << "Could not create the OpenGL 3.3 Core window.\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const int result = run(window, smokeTest);
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
