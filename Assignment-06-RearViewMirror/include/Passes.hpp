#pragma once
#include "Camera.hpp"
#include "Mirror.hpp"
#include "Framebuffer.hpp"
#include "Scene.hpp"

inline void clearTarget(int w, int h)
{
    glViewport(0, 0, w, h);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glClearColor(0.10f, 0.10f, 0.10f, 1);
    glClearDepth(1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

inline void beginWindow(int w, int h)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK);
    clearTarget(w, h);
}

inline glm::mat4 rearProjection(const Framebuffer& target)
{
    return glm::perspective(glm::radians(35.f), float(target.width())/target.height(), 0.1f, 80.f);
}

inline void renderRear(const Scene& scene, const Camera& camera, const Framebuffer& target)
{
    target.bind();
    clearTarget(target.width(), target.height());
    scene.render(camera.rearView(), rearProjection(target), camera.position);
}

// The cleared window is already bound for drawing.
inline void previewRear(const Framebuffer& target, int w, int h)
{
    const double scale = std::min(double(w)/target.width(), double(h)/target.height());
    const int width = std::max(1, int(std::round(scale * target.width())));
    const int height = std::max(1, int(std::round(scale * target.height())));
    const int x = (w-width)/2, y = (h-height)/2;
    target.bind();
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, target.width(), target.height(), x, y, x+width, y+height,
                      GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
}

inline void renderForward(const Scene& scene, const Camera& camera, int width, int height)
{
    const auto projection = glm::perspective(glm::radians(camera.fov),
                                             float(width)/height, 0.1f, 80.f);
    scene.render(camera.view(), projection, camera.position);
}

struct PassCounts {
    int rear = 0, forward = 0, overlay = 0, preview = 0;
};

inline void renderFrame(const Scene& scene, const Camera& camera, const Framebuffer& target,
                        const Mirror& mirror, MirrorSettings settings, int w, int h,
                        bool preview, PassCounts* counts = nullptr)
{
    if (w <= 0 || h <= 0) return;
    const auto area = mirrorLayout(w,h);
    const bool show = settings.visible && area.width > 0;
    if (preview || show) {
        renderRear(scene,camera,target);
        if (counts) ++counts->rear;
    }
    beginWindow(w,h);
    if (preview) {
        previewRear(target,w,h);
        if (counts) ++counts->preview;
        return;
    }
    renderForward(scene,camera,w,h);
    if (counts) ++counts->forward;
    if (show) {
        mirror.draw(target.texture(),w,h,area,settings);
        if (counts) ++counts->overlay;
    }
}
