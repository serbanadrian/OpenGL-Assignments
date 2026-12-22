#pragma once

#include <glad/glad.h>

class Cube {
public:
    Cube();
    ~Cube();
    Cube(const Cube&) = delete;
    Cube& operator=(const Cube&) = delete;
    void draw(bool floor = false) const;

private:
    GLuint vao = 0, vbo = 0;
};

class Texture {
public:
    explicit Texture(const char* path);
    void bind() const;
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

private:
    GLuint id = 0;
};
