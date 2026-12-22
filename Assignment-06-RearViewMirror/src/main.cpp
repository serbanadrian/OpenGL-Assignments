#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "Camera.hpp"
#include "Scene.hpp"
#include "Passes.hpp"
#include "SmokeTest.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
constexpr char windowTitle[] = "OpenGL - Assignment 06 - Rear View Mirror";

Camera& cameraFor(GLFWwindow* window)
{
    return *static_cast<Camera*>(glfwGetWindowUserPointer(window));
}

void interactive(GLFWwindow* window, const Scene& scene, const Framebuffer& target, bool preview)
{
    Camera camera;
    glfwSetWindowUserPointer(window, &camera);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (action != GLFW_PRESS) return;
        if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        if (key == GLFW_KEY_R) cameraFor(w).reset();
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        cameraFor(w).look(x, y);
    });
    glfwSetScrollCallback(window, [](GLFWwindow* w, double, double y) {
        cameraFor(w).zoom(y);
    });
    glfwSetWindowFocusCallback(window, [](GLFWwindow* w, int) {
        cameraFor(w).discardMouseDelta();
    });
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    auto down = [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0 || glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
            if (!glfwWindowShouldClose(window)) glfwWaitEvents();
            previous = glfwGetTime();
            camera.discardMouseDelta();
            continue;
        }
        const double now = glfwGetTime();
        camera.move(float(down(GLFW_KEY_W) - down(GLFW_KEY_S)),
                    float(down(GLFW_KEY_D) - down(GLFW_KEY_A)), float(now - previous));
        previous = now;
        renderRear(scene, camera, target);
        beginWindow(width, height);
        if (preview) {
            previewRear(target, width, height);
        } else {
            const auto projection = glm::perspective(glm::radians(camera.fov),
                                                     float(width)/height, 0.1f, 80.f);
            scene.render(camera.view(), projection, camera.position);
        }
        glfwSwapBuffers(window);
    }
    glfwSetKeyCallback(window, nullptr);
    glfwSetCursorPosCallback(window, nullptr);
    glfwSetScrollCallback(window, nullptr);
    glfwSetWindowFocusCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
}

int run(GLFWwindow* window, bool smokeTest, bool preview)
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

    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10f, 0.10f, 0.10f, 1.0f);
    try {
        Scene scene;
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("Scene initialization failed");
        if (smokeTest) {
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            if (width <= 0 || height <= 0) throw std::runtime_error("No drawable area");
            glViewport(0, 0, width, height);
            smoke::validate(scene, width, height);
            glfwSwapBuffers(window);
        } else {
            Framebuffer target(640, 240);
            interactive(window, scene, target, preview);
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\nWorking directory: " << std::filesystem::current_path()
                  << "\nRun from Assignment-06-RearViewMirror.\n";
        return EXIT_FAILURE;
    }
    if (glGetError() != GL_NO_ERROR) {
        std::cerr << "OpenGL error during rendering or cleanup.\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
} // namespace

int main(int argc, char** argv)
{
    const bool smokeTest = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    const bool preview = argc == 2 && std::string_view(argv[1]) == "--preview-rear";
    if (argc > 1 && !smokeTest && !preview) {
        std::cerr << "Usage: rear_view_mirror [--smoke-test | --preview-rear]\n";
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

    const int result = run(window, smokeTest, preview);
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
