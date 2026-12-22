#pragma once
#include <glad/glad.h>

class Framebuffer {
public:
    Framebuffer(int width, int height) { resize(width, height); }
    ~Framebuffer();
    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    void resize(int width, int height);
    void bind() const { glBindFramebuffer(GL_FRAMEBUFFER, id); }
    GLuint texture() const { return color; }
    int width() const { return w; }
    int height() const { return h; }

private:
    Framebuffer() = default;
    GLuint id = 0, color = 0, depth = 0;
    int w = 0, h = 0;
};
