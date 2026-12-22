#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "Camera.hpp"
#include "Cube.hpp"
#include "Shader.hpp"
#include "SmokeTest.hpp"

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <iostream>
#include <string_view>

namespace {
void checkGL(const char* stage)
{
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        throw std::runtime_error(std::string(stage) + ": GL error " + std::to_string(error));
    }
}

void draw(const Cube& cube, const char* label, bool test)
{
    if (!test) {
        cube.draw();
        return;
    }
    GLuint query = 0, samples = 0;
    glGenQueries(1, &query);
    glBeginQuery(GL_SAMPLES_PASSED, query);
    cube.draw();
    glEndQuery(GL_SAMPLES_PASSED);
    glGetQueryObjectuiv(query, GL_QUERY_RESULT, &samples);
    glDeleteQueries(1, &query);
    std::cout << label << " samples passed: " << samples << '\n';
    if (!samples) {
        throw std::runtime_error(std::string(label) + " produced no visible samples");
    }
}

enum class Mode { Baseline = 1, StaticEmission = 2 };
constexpr float emissionIntensity = 0.8f;

struct Controls {
    Camera camera;
    Mode mode = Mode::StaticEmission;
};

const char* title(Mode mode)
{
    return mode == Mode::Baseline ? "OpenGL Emission Maps - 1 Lighting Maps Baseline"
                                  : "OpenGL Emission Maps - 2 Static Emission Map";
}

void selectMode(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS || (key != GLFW_KEY_1 && key != GLFW_KEY_2)) return;
    auto& mode = static_cast<Controls*>(glfwGetWindowUserPointer(window))->mode;
    const Mode next = key == GLFW_KEY_1 ? Mode::Baseline : Mode::StaticEmission;
    if (next != mode) {
        mode = next;
        glfwSetWindowTitle(window, title(mode));
        std::cout << title(mode) << std::endl;
    }
}

void render(GLFWwindow* window, bool smokeTest)
{
    Shader lighting("shaders/lighting.vert", "shaders/lighting.frag");
    Shader lamp("shaders/light.vert", "shaders/light.frag");
    Cube cube;
    Texture diffuse("assets/textures/container2.png", 0);
    Texture specular("assets/textures/container2_specular.png", 1);
    Texture emission("assets/textures/matrix.jpg", 2);

    const glm::vec3 lightPosition(1.2f, 1.0f, 1.6f);
    const glm::vec3 lightColor(1.0f);
    const glm::mat4 identity(1.0f);
    lighting.use();
    lighting.set("model", identity);
    lighting.set("material.diffuse", 0);
    lighting.set("material.specular", 1);
    lighting.set("material.emission", 2);
    lighting.set("material.shininess", 32.0f);
    lighting.set("light.position", lightPosition);
    lamp.use();
    lamp.set("model", glm::scale(glm::translate(identity, lightPosition), glm::vec3(0.2f)));
    lamp.set("lightColor", lightColor);

    Controls controls;
    Camera& camera = controls.camera;
    if (!smokeTest) {
        glfwSetWindowUserPointer(window, &controls);
        glfwSetKeyCallback(window, selectMode);
        glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
            static_cast<Controls*>(glfwGetWindowUserPointer(w))->camera.look(x, y);
        });
        glfwSetScrollCallback(window, [](GLFWwindow* w, double, double offset) {
            auto& cam = static_cast<Controls*>(glfwGetWindowUserPointer(w))->camera;
            cam.fov = std::clamp(cam.fov - float(offset), 15.0f, 75.0f);
        });
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10f, 0.10f, 0.10f, 1.0f);
    checkGL("Scene initialization");

    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0) {
            if (smokeTest) {
                throw std::runtime_error("Empty framebuffer");
            }
            glfwWaitEvents();
            previous = glfwGetTime();
            continue;
        }
        const double now = glfwGetTime();
        if (!smokeTest) {
            camera.move(window, float(now - previous));
        }
        previous = now;
        const auto view = glm::lookAt(camera.position, camera.position + camera.forward(),
                                      glm::vec3(0, 1, 0));
        const auto projection = glm::perspective(glm::radians(camera.fov),
                                                 float(width) / height, 0.1f, 100.0f);
        glViewport(0, 0, width, height);
        auto drawScene = [&](Mode mode, float intensity, glm::vec3 light) {
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            lighting.use();
            lighting.set("emissionEnabled", int(mode == Mode::StaticEmission));
            lighting.set("material.emissionIntensity", intensity);
            lighting.set("light.ambient", light * 0.2f);
            lighting.set("light.diffuse", light * 0.8f);
            lighting.set("light.specular", light);
            lighting.set("view", view);
            lighting.set("projection", projection);
            lighting.set("cameraPosition", camera.position);
            draw(cube, "Container", smokeTest);

            lamp.use();
            lamp.set("view", view);
            lamp.set("projection", projection);
            draw(cube, "Lamp", smokeTest);
        };

        if (smokeTest) {
            auto capture = [&](Mode mode, float intensity, glm::vec3 light) {
                drawScene(mode, intensity, light);
                auto frame = smoke::read(width, height);
                checkGL("Drawing and readback");
                return frame;
            };
            const glm::vec3 off(0.0f);
            const auto base = capture(Mode::Baseline, emissionIntensity, lightColor);
            const auto enabled = capture(Mode::StaticEmission, emissionIntensity, lightColor);
            const auto dark = capture(Mode::Baseline, emissionIntensity, off);
            const auto isolated = capture(Mode::StaticEmission, emissionIntensity, off);
            const auto zero = capture(Mode::StaticEmission, 0.0f, lightColor);
            const auto restored = capture(Mode::Baseline, emissionIntensity, lightColor);
            smoke::compare(base, enabled, dark, isolated, zero, restored);
            smoke::save(base, width, height, "baseline.ppm");
            smoke::save(enabled, width, height, "static.ppm");
            smoke::save(isolated, width, height, "isolated.ppm");
        } else {
            drawScene(controls.mode, emissionIntensity, lightColor);
        }
        glfwSwapBuffers(window);
        glfwPollEvents();
        if (smokeTest || glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            break;
        }
    }
    glUseProgram(0);
    glfwSetKeyCallback(window, nullptr);
    glfwSetCursorPosCallback(window, nullptr);
    glfwSetScrollCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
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

    glfwSwapInterval(1);
    try {
        render(window, smokeTest);
        checkGL("Scene cleanup");
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\nWorking directory: " << std::filesystem::current_path()
                  << "\nLaunch from the Assignment-04-EmissionMaps folder.\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
} // namespace

int main(int argc, char** argv)
{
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
    GLFWwindow* window = glfwCreateWindow(1280, 720, title(Mode::StaticEmission), nullptr, nullptr);
    if (!window) {
        std::cerr << "Could not create an OpenGL 3.3 Core window.\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const int result = run(window, argc == 2 && std::string_view(argv[1]) == "--smoke-test");
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
