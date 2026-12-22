#include "Framebuffer.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

Framebuffer::~Framebuffer()
{
    glDeleteFramebuffers(1, &id);
    glDeleteRenderbuffers(1, &depth);
    glDeleteTextures(1, &color);
}

// Allocate between passes. Leave framebuffer, renderbuffer and unit 0 unbound.
void Framebuffer::resize(int width, int height)
{
    if (width <= 0 || height <= 0) throw std::invalid_argument("Non-positive framebuffer size");
    if (width == w && height == h) return;
    GLint textureLimit = 0, depthLimit = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &textureLimit);
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &depthLimit);
    if (std::max(width, height) > std::min(textureLimit, depthLimit))
        throw std::invalid_argument("Framebuffer dimensions exceed GL limits");

    // Commit only a complete replacement. The temporary owns partial allocations
    // on failure and the previous attachments on success.
    Framebuffer next;
    glGenFramebuffers(1, &next.id);
    glGenTextures(1, &next.color);
    glGenRenderbuffers(1, &next.depth);
    if (!next.id || !next.color || !next.depth)
        throw std::runtime_error("Failed to allocate framebuffer handles");
    next.bind();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, next.color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, next.color, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, next.depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, next.depth);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    const GLenum error = glGetError();
    if (error != GL_NO_ERROR || status != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Framebuffer " + std::to_string(width) + "x" +
            std::to_string(height) + " status " + std::to_string(status) +
            " GL error " + std::to_string(error));

    std::swap(id, next.id);
    std::swap(color, next.color);
    std::swap(depth, next.depth);
    w = width;
    h = height;
}
