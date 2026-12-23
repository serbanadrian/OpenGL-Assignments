#include "Dice.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>

namespace {
constexpr int vertexCount = 36;

std::array<Vertex, vertexCount> makeCube()
{
    std::array<Vertex, vertexCount> vertices{};
    size_t i = 0;
    auto face = [&](int id, glm::vec3 normal, glm::vec3 up) {
        // U increases to the viewer's right. U cross V points outward.
        const auto right = glm::cross(up, normal);
        for (glm::vec2 uv : {glm::vec2(0,0), {1,0}, {1,1}, {0,0}, {1,1}, {0,1}}) {
            auto p = normal + right*(2*uv.x-1) + up*(2*uv.y-1);
            vertices.at(i++) = {p, normal, uv, id};
        }
    };
    face(1, {0,0,1}, {0,1,0});
    face(6, {0,0,-1}, {0,1,0});
    face(2, {0,1,0}, {0,0,-1});
    face(5, {0,-1,0}, {0,0,1});
    face(3, {1,0,0}, {0,1,0});
    face(4, {-1,0,0}, {0,1,0});
    return vertices;
}
} // namespace

Dice::Dice()
{
    const auto vertices = makeCube();
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glVertexAttribIPointer(3, 1, GL_INT, sizeof(Vertex),
                           reinterpret_cast<void*>(offsetof(Vertex, face)));
    for (GLuint i = 0; i < 4; ++i) glEnableVertexAttribArray(i);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (!vao || !vbo || glGetError() != GL_NO_ERROR) {
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        throw std::runtime_error("Dice geometry initialization failed");
    }
}

Dice::~Dice()
{
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}

void Dice::draw() const
{
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

View presentation(int width, int height, const DiceController& controller)
{
    if (width <= 0 || height <= 0) throw std::invalid_argument("No drawable area");
    const float aspect = float(width)/height;
    // Retain Phase 1 framing. At close zoom also fit the bounding sphere
    // inside 95% of the narrower field of view, independent of orientation.
    const float requested = float(controller.distance()) / std::min(1.f, 2.f*aspect);
    const float slope = 0.95f * std::min(1.f,aspect) * glm::tan(glm::radians(22.5f));
    const float fit = glm::sqrt(3.f) / glm::sin(glm::atan(slope));
    const glm::vec3 eye(0, 0, std::max(requested,fit));
    const auto tilt = glm::rotate(glm::mat4(1), glm::radians(float(controller.x())), glm::vec3(1,0,0));
    // At extreme distances keep the depth interval close to the cube.
    const float nearPlane = eye.z > 46.f ? eye.z - 4.f : 0.1f;
    return {glm::rotate(tilt, glm::radians(float(controller.y())), glm::vec3(0,1,0)),
            glm::lookAt(eye, glm::vec3(0), glm::vec3(0,1,0)),
            glm::perspective(glm::radians(45.f), aspect, nearPlane, std::max(50.f,eye.z+4.f)), eye};
}

void renderDice(const Dice& dice, const Shader& shader, const View& state, int width, int height)
{
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader.use();
    shader.set("model", state.model);
    shader.set("view", state.view);
    shader.set("projection", state.projection);
    shader.set("eye", state.eye);
    shader.set("light", glm::vec3(-3,4,5));
    shader.set("shininess", 32.f);
    dice.draw();
    glUseProgram(0);
}
