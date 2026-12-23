#include "Mirror.hpp"
#include <algorithm>
#include <stdexcept>

Rect mirrorLayout(int width, int height)
{
    // Whole 8:3 blocks keep the image exact within 40% width and 30% height.
    if (width < 20 || height < 10) return {};
    const int blocks = std::min(width/20, height/10);
    const int margin = std::max(1, height/45);
    return {(width-8*blocks)/2, height-margin-3*blocks, 8*blocks, 3*blocks};
}

Housing housingFor(Rect image)
{
    if (!image.height) return {};
    const int t = std::clamp((image.height+9)/19, 1, 32);
    const int radius = std::clamp((image.height+7)/14, 1, std::min(48,image.height/2));
    // Keep the original top gap and move the glass down by one wall thickness.
    return {{image.x-t, image.y-2*t, image.width+2*t, image.height+2*t}, t, radius};
}

Mirror::Mirror()
{
    // Counterclockwise clip-space triangles, UV origin at lower left.
    constexpr float vertices[] = {
        -1,-1, 0,0,   1,-1, 1,0,   1, 1, 1,1,
        -1,-1, 0,0,   1, 1, 1,1,  -1, 1, 0,1
    };
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), nullptr);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float),
                          reinterpret_cast<void*>(2*sizeof(float)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (glGetError() != GL_NO_ERROR || !vao || !vbo) {
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        throw std::runtime_error("Mirror quad initialization failed");
    }
}

Mirror::~Mirror()
{
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}

void Mirror::draw(GLuint texture, int width, int height, Rect area, MirrorSettings settings) const
{
    if (!settings.visible || !area.width || !area.height) return;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    const auto frame = housingFor(area);
    if (settings.refined) area = frame.outer;
    glViewport(area.x, area.y, area.width, area.height);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_CULL_FACE);
    glBlendEquation(GL_FUNC_ADD);
    if (settings.refined) {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glDisable(GL_BLEND);
    }
    glDisable(GL_SCISSOR_TEST);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    shader.use();
    shader.set("frame", glm::vec3(area.width,area.height,settings.refined ? frame.thickness : 0));
    shader.set("radius", float(frame.radius));
    shader.set("rearViewTexture", 0);
    shader.set("flipHorizontal", int(settings.flip));
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glUseProgram(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ZERO);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, width, height);
}
