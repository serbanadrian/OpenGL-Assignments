#include "Cube.hpp"

#include <glm/glm.hpp>
#include <stb_image.h>
#include <array>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
struct Vertex {
    glm::vec3 position, normal;
    glm::vec2 uv;
};

// Local right and up define the UV orientation as seen from outside each face.
struct Face {
    glm::vec3 right, up;
};

constexpr Face faces[] = {
    {{ 1, 0, 0}, {0, 1,  0}}, // front
    {{-1, 0, 0}, {0, 1,  0}}, // back
    {{ 0, 0,-1}, {0, 1,  0}}, // right
    {{ 0, 0, 1}, {0, 1,  0}}, // left
    {{ 1, 0, 0}, {0, 0, -1}}, // top
    {{ 1, 0, 0}, {0, 0,  1}}  // bottom
};
constexpr glm::vec2 corners[] = {{0,0}, {1,0}, {1,1}, {0,0}, {1,1}, {0,1}};
constexpr GLsizei vertexCount = std::size(faces) * std::size(corners);
} // namespace

Cube::Cube()
{
    std::array<Vertex, vertexCount> vertices;
    size_t index = 0;
    for (const auto& face : faces) {
        const auto normal = glm::cross(face.right, face.up);
        for (auto uv : corners) {
            auto position = normal * 0.5f + face.right * (uv.x - 0.5f) + face.up * (uv.y - 0.5f);
            vertices[index++] = {position, normal, uv};
        }
    }

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));
    for (GLuint i = 0; i < 3; ++i) {
        glEnableVertexAttribArray(i);
    }
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

Cube::~Cube()
{
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}

void Cube::draw(bool floor) const
{
    glBindVertexArray(vao);
    // The top face doubles as a six-vertex floor plane.
    if (floor) glDrawArrays(GL_TRIANGLES, 4 * 6, 6);
    else glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

Texture::Texture(const char* path)
{
    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);
    auto* pixels = stbi_load(path, &width, &height, &channels, 0);
    if (!pixels) {
        throw std::runtime_error(std::string("Texture load failed: ") + path + ": " +
                                 stbi_failure_reason());
    }
    // stb_image returns gray, gray+alpha, RGB or RGBA.
    const GLenum formats[] = {GL_RED, GL_RG, GL_RGB, GL_RGBA};
    const GLenum format = formats[channels - 1];
    glGenTextures(1, &id);
    bind();
    if (channels <= 2) {
        const GLint swizzle[] = {GL_RED, GL_RED, GL_RED, channels == 2 ? GL_GREEN : GL_ONE};
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    stbi_image_free(pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    std::cout << path << ": " << width << "x" << height << ", channels " << channels << '\n';
}

void Texture::bind() const
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, id);
}

Texture::~Texture()
{
    glDeleteTextures(1, &id);
}
