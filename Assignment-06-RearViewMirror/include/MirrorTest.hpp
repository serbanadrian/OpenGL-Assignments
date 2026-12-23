#pragma once
#include "Mirror.hpp"
#include "SmokeTest.hpp"
#include "RefinementTest.hpp"
#include <GLFW/glfw3.h>

struct MirrorProbe {
    GLuint vao, vbo;
    explicit MirrorProbe(const Mirror& mirror) : vao(mirror.vao), vbo(mirror.vbo) {}
    bool live() const { return glIsVertexArray(vao) && glIsBuffer(vbo); }
    bool released() const { return !glIsVertexArray(vao) && !glIsBuffer(vbo); }
};

namespace smoke {
inline Rect checkLayout(int w, int h)
{
    const Rect r = mirrorLayout(w,h);
    std::cout << "Layout " << w << "x" << h << " at " << r.x << "," << r.y
              << " size " << r.width << "x" << r.height << '\n';
    if (w < 20 || h < 10) {
        require(!r.width && !r.height, "Unsafe tiny layout");
        return r;
    }
    require(r.width > 0 && r.height > 0 && r.x >= 0 && r.y >= 0 &&
            r.width*3 == r.height*8 && std::abs(w-r.width-2*r.x) <= 1 &&
            r.y+r.height == h-std::max(1,h/45) && r.width <= w*0.4 && r.height <= h*0.3 &&
            (r.width+8 > w*0.4 || r.height+3 > h*0.3), "Mirror layout failed");
    return r;
}

// Both readbacks use bottom-left origins. Sample destination pixel centers
// in source texel coordinates, including GL_CLAMP_TO_EDGE at the boundaries.
inline Image verifyOverlay(const Image& raw, const Image& before, const Image& after,
                           int w, int h, Rect r, bool flip)
{
    Image crop;
    int maximum = 0;
    size_t sum = 0, changed = 0;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t k = 3*(size_t(y)*w+x);
            const int i = x-r.x, j = y-r.y;
            if (i < 0 || j < 0 || i >= r.width || j >= r.height) {
                require(std::equal(before.begin()+k, before.begin()+k+3, after.begin()+k),
                        "Forward pixels changed outside overlay");
                continue;
            }
            const double u = std::clamp(((flip ? r.width-1-i : i)+0.5)*640/r.width-0.5,0.,639.);
            const double v = std::clamp((j+0.5)*240/r.height-0.5,0.,239.);
            const int a = int(u), b = int(v);
            int delta = 0;
            for (int c = 0; c < 3; ++c) {
                auto row = [&](int t) {
                    const int p = (640*t+a)*3+c;
                    return raw[p]*(1-(u-a)) + raw[p+(a<639 ? 3 : 0)]*(u-a);
                };
                const int ref = int(std::round(row(b)*(1-(v-b))+row(std::min(b+1,239))*(v-b)));
                const int d = std::abs(ref-after[k+c]);
                crop.push_back(after[k+c]);
                sum += d;
                delta = std::max(delta,d);
            }
            changed += delta != 0;
            maximum = std::max(maximum,delta);
        }
    }
    std::cout << "Overlay flip " << flip << " max " << maximum << " MAE "
              << double(sum)/crop.size() << " changed " << changed << " ("
              << 300.*changed/crop.size() << "%)\n";
    require(maximum <= (r.width == 640 ? 0 : 1),
            "Overlay differs from CPU reference");
    return crop;
}

inline void checkObjects(const Image& image, Rect r, bool flip)
{
    auto patch = [&](int x, int y, const char* name, auto matches) {
        // Phase 2 independently depth-checks these three native locations.
        const int i = int((x+0.5)*r.width/640);
        const int cx = flip ? r.width-1-i : i;
        const int cy = int((y+0.5)*r.height/240);
        int hits = 0;
        for (int j = cy-4; j <= cy+4; ++j)
            for (int k = cx-4; k <= cx+4; ++k) {
                const int p = (j*r.width+k)*3;
                hits += matches(image[p],image[p+1],image[p+2]);
            }
        std::cout << name << " at " << r.x+cx << "," << r.y+cy << " " << hits << "/81\n";
        require(hits >= 50, "Wrong mirror content");
    };
    patch(175,83,"Blue",[](int r,int g,int b){return b > g && b > 2*r;});
    patch(485,73,"Red",[](int r,int g,int b){return r > 2*g && r > 2*b;});
    patch(292,33,"Floor",[](int r,int g,int b){return r > 50 && g > 50 && std::abs(r-b)<15;});
}

inline void validateMirror(GLFWwindow* window, const Scene& scene)
{
    for (auto size : {glm::ivec2(1280,720), {1920,1080}, {800,600}, {2560,1080},
                      {600,900}, {32,18}, {1,1}, {0,720}, {1280,0}})
        checkLayout(size.x,size.y);

    Framebuffer target(640,240);
    const auto resources = [&] {
        Mirror mirror;
        const MirrorProbe probe(mirror);
        require(probe.live(), "Missing quad resources");
        Camera camera;
        MirrorSettings settings;
        settings.refined = false; // Preserve all Phase 3 checks in Classic.
        require(settings.visible && settings.flip, "Incorrect defaults");
        int w, h;
        glfwGetFramebufferSize(window,&w,&h);
        Rect layout = checkLayout(w,h);
        std::vector<float> depth;
        auto frame = [&](const char* name, Rect r) {
            std::cout << "Testing " << name << '\n';
            renderRear(scene,camera,target);
            const auto raw = readFrame(depth,"",640,240,true);
            beginWindow(w,h);
            renderForward(scene,camera,w,h);
            const auto before = readFrame(depth,"",w,h,false);
            const auto sceneDepth = depth;
            // Make any accidental depth testing reject every overlay fragment.
            glDepthFunc(GL_NEVER);
            mirror.draw(target.texture(),w,h,r,settings);
            glDepthFunc(GL_LESS);
            const auto after = readFrame(depth,name,w,h,false);
            require(depth == sceneDepth, "Overlay changed scene depth");
            if (!settings.visible) {
                require(before == after, "Hidden mirror changed forward image");
                return Image{};
            }
            require(glIsEnabled(GL_DEPTH_TEST) && state(GL_DEPTH_WRITEMASK) &&
                    !glIsEnabled(GL_BLEND) && !glIsEnabled(GL_SCISSOR_TEST) &&
                    !glIsEnabled(GL_CULL_FACE) && !state(GL_VERTEX_ARRAY_BINDING) &&
                    !state(GL_CURRENT_PROGRAM) && state(GL_ACTIVE_TEXTURE) == GL_TEXTURE0 &&
                    !state(GL_TEXTURE_BINDING_2D), "Overlay state leaked");
            return verifyOverlay(raw,before,after,w,h,r,settings.flip);
        };
        validateRefinement(scene,target,mirror,w,h);
        auto initial = frame("mirror",layout);
        if (layout.width >= 320) checkObjects(initial,layout,true);
        settings.toggleFlip();
        auto plain = frame("plain",layout);
        if (layout.width >= 320) checkObjects(plain,layout,false);
        require(initial != plain, "Inversion ineffective");
        require(w >= 640 && h >= 240, "Native comparison requires 640x240 drawable");
        const Rect native{0,0,640,240};
        frame("one-to-one",native);
        settings.toggleVisibility();
        frame("hidden",layout);
        settings.toggleFlip();
        settings.toggleVisibility();
        frame("one-to-one-flip",native);
        compare(initial,frame("shown",layout),0);
        auto change = [&](const char* name) {
            auto result = frame(name,layout);
            size_t changed = 0;
            for (size_t i = 0; i < result.size(); i += 3)
                changed += std::abs(result[i]-initial[i]) > 15 ||
                           std::abs(result[i+1]-initial[i+1]) > 15 ||
                           std::abs(result[i+2]-initial[i+2]) > 15;
            std::cout << name << " changed (>15) " << changed << '\n';
            require(changed > result.size()/30, "Stale mirror");
            camera.reset();
        };
        camera.position.x += 1;
        change("mirror-moved");
        camera.yaw += 15;
        change("mirror-yaw");
        camera.pitch += 10;
        change("mirror-pitch");
        camera.zoom(10);
        compare(initial,frame("mirror-zoom",layout),0);
        camera.reset();
        compare(initial,frame("mirror-reset",layout),0);

        for (auto size : {glm::ivec2(800,600), {600,900}, {1024,432}}) {
            glfwSetWindowSize(window,size.x,size.y);
            glfwPollEvents();
            glfwGetFramebufferSize(window,&w,&h);
            require(w > 0 && h > 0, "Empty resized drawable");
            std::cout << "Actual drawable " << w << "x" << h << '\n';
            layout = checkLayout(w,h);
            const auto name = "window-"+std::to_string(w)+"x"+std::to_string(h);
            frame(name.c_str(),layout);
            refinedFrame(scene,target,mirror,w,h,"refined-"+name);
            glfwSwapBuffers(window);
        }
        return probe;
    }();
    require(resources.released() && glGetError() == GL_NO_ERROR, "Mirror cleanup failed");
    std::cout << "Mirror checks passed\n";
}
} // namespace smoke
