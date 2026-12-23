#pragma once

#include "Passes.hpp"
#include "Scene.hpp"
#include <algorithm>
#include <filesystem>
#include <string>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace smoke {
inline void require(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

using Image = std::vector<unsigned char>;

inline GLint state(GLenum key)
{
    GLint value = 0;
    glGetIntegerv(key, &value);
    return value;
}

inline void checkTarget(int w, int h, bool custom)
{
    GLint viewport[4]{};
    glGetIntegerv(GL_VIEWPORT, viewport);
    require(!viewport[0] && !viewport[1] && viewport[2] == w && viewport[3] == h,
            "Unexpected viewport");
    const int draw = state(GL_DRAW_FRAMEBUFFER_BINDING);
    require(draw == state(GL_READ_FRAMEBUFFER_BINDING) && (draw != 0) == custom,
            "Unexpected framebuffer bindings");
    const int buffer = custom ? GL_COLOR_ATTACHMENT0 : GL_BACK;
    require(state(GL_DRAW_BUFFER) == buffer && state(GL_READ_BUFFER) == buffer,
            "Unexpected draw/read buffer");
}

struct Handles {
    GLuint framebuffer, color, depth;
    void checkDeleted() const
    {
        require(!glIsFramebuffer(framebuffer) && !glIsTexture(color) &&
                !glIsRenderbuffer(depth), "Resource still live");
    }
};

inline Handles inspect(const Framebuffer& target, int w, int h)
{
    target.bind();
    require(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
            "Incomplete framebuffer");
    auto attachment = [](GLenum point, GLenum field) {
        GLint value = 0;
        glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, point, field, &value);
        return GLuint(value);
    };
    Handles ids{GLuint(state(GL_FRAMEBUFFER_BINDING)),
                attachment(GL_COLOR_ATTACHMENT0, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME),
                attachment(GL_DEPTH_ATTACHMENT, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)};
    require(ids.color == target.texture() && target.width() == w && target.height() == h &&
            attachment(GL_COLOR_ATTACHMENT0, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE) == GL_TEXTURE &&
            attachment(GL_DEPTH_ATTACHMENT, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE) == GL_RENDERBUFFER,
            "Incorrect attachments");
    glBindTexture(GL_TEXTURE_2D, ids.color);
    glBindRenderbuffer(GL_RENDERBUFFER, ids.depth);
    auto color = [](GLenum key) {
        GLint value = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, key, &value);
        return value;
    };
    auto depth = [](GLenum key) {
        GLint value = 0;
        glGetRenderbufferParameteriv(GL_RENDERBUFFER, key, &value);
        return value;
    };
    require(color(GL_TEXTURE_WIDTH) == w && color(GL_TEXTURE_HEIGHT) == h &&
            color(GL_TEXTURE_INTERNAL_FORMAT) == GL_RGB8 &&
            depth(GL_RENDERBUFFER_WIDTH) == w && depth(GL_RENDERBUFFER_HEIGHT) == h &&
            depth(GL_RENDERBUFFER_INTERNAL_FORMAT) == GL_DEPTH_COMPONENT24,
            "Wrong storage format or size");
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    std::cout << "Complete RGB8 texture + D24 renderbuffer " << w << "x" << h << '\n';
    return ids;
}

inline void compare(const Image& a, const Image& b, int width = 0, int height = 0)
{
    int maximum = 0;
    size_t changed = 0, sum = 0;
    require(a.size() == b.size(), "Comparison dimensions differ");
    for (size_t i = 0; i < a.size(); i += 3) {
        int delta = 0;
        for (int c = 0; c < 3; ++c) {
            const int d = std::abs(a[i+c]-b[i+c]);
            sum += d;
            delta = std::max(delta, d);
        }
        if (delta > (width ? 1 : 0)) {
            require(width > 0, "Repeated rendering changed");
            // Slat underside meets the shutter at y=2.012, z=11.74.
            const float scale = height / (2 * std::tan(glm::radians(22.5f)) * 11.74f);
            const float x = float((i/3)%width)+0.5f, y = float((i/3)/width)+0.5f;
            require(std::abs(x-width*0.5f) <= 2.45f*scale+1 &&
                    std::abs(y-height*0.5f-0.412f*scale) <= 0.5f && delta <= 80,
                    "Unexpected discrepancy outside shutter seam or excessive contrast");
        }
        changed += delta != 0;
        maximum = std::max(maximum, delta);
    }
    std::cout << "RGB max " << maximum << " MAE " << double(sum)/a.size()
              << " changed " << changed << " (" << 300.0*changed/a.size() << "%)\n";
    require(double(sum)/a.size() < 0.05 && changed <= a.size()/300, "RGB mismatch");
}

inline Image readFrame(std::vector<float>& depth, const char* name, int width, int height, bool custom, bool preview = false)
{
    checkTarget(width, height, custom);
    const size_t pixels = size_t(width)*height;
    depth.resize(pixels);
    Image rgb(3 * pixels);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    glReadPixels(0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    require(glGetError() == GL_NO_ERROR, "GL error drawing or reading frame");
    size_t covered = 0;
    for (auto z : depth) covered += z < 1;
    auto range = std::minmax_element(rgb.begin(), rgb.end());
    std::cout << name << " " << width << "x" << height << " depth pixels " << covered
              << ", RGB range " << int(*range.first) << "-" << int(*range.second) << '\n';
    require((preview || covered > pixels/2) && *range.second - *range.first > 60, "Empty scene");
    if (!name[0]) return rgb;
    std::ofstream file(std::string("build/phase3/") + name + ".ppm", std::ios::binary);
    file.exceptions(std::ios::failbit | std::ios::badbit);
    file << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = height-1; y >= 0; --y)
        file.write(reinterpret_cast<const char*>(rgb.data() + size_t(y)*width*3), width*3);
    file.close();
    return rgb;
}

inline void validate(const Scene& scene, int w, int h)
{
    Camera camera;
    const auto initial = camera.view();
    camera.move(1, 1, 0.03f);
    camera.look(10, 10);
    camera.look(80, 60);
    camera.zoom(7);
    require(camera.view() != initial && camera.fov != 45, "Camera did not change");
    camera.reset();
    require(camera.view() == initial && camera.fov == 45 && camera.yaw == -90 &&
            camera.pitch == 0 && camera.position == glm::vec3(0, 1.6f, 0), "Reset failed");
    const auto rear = camera.rearView();
    require(camera.view() == initial, "Rear view modified the camera");
    std::cout << "Camera reset and non-mutating rear view passed\n";

    std::filesystem::create_directories("build/phase3");
    auto projection = glm::perspective(glm::radians(camera.fov), float(w)/h, 0.1f, 80.f);
    Framebuffer target(640, 240);
    inspect(target, 640, 240);
    const size_t count = size_t(w)*h;
    std::vector<float> depth;
    auto read = [&](const char* name, int width, int height, bool custom, bool preview = false) {
        return readFrame(depth, name, width, height, custom, preview);
    };

    auto capture = [&](const char* name, const glm::mat4& view) {
        renderRear(scene, camera, target);
        checkTarget(640, 240, true);
        beginWindow(w, h);
        scene.render(view, projection, camera.position);
        return read(name, w, h, false);
    };

    // Test a 9x9 patch around a known world point. Depth distinguishes the
    // foreground face from walls behind it, even if they have similar colors.
    auto probe = [&](const Image& image, const glm::mat4& view, glm::vec3 center,
                     const char* label, float expectedDepth, auto matches) {
        auto clip = projection * view * glm::vec4(center, 1);
        int x = int((clip.x / clip.w + 1) * w/2);
        int y = int((clip.y / clip.w + 1) * h/2);
        require(clip.w > 0 && x >= 4 && x < w-4 && y >= 4 && y < h-4, "Probe out of view");
        int hits = 0;
        for (int j = y-4; j <= y+4; ++j) {
            for (int i = x-4; i <= x+4; ++i) {
                size_t k = size_t(j)*w+i;
                float distance = 8.f / (80.f - depth[k]*79.9f);
                if (std::abs(distance - expectedDepth) < 0.35f &&
                    matches(image[k*3], image[k*3+1], image[k*3+2])) ++hits;
            }
        }
        std::cout << label << " (" << x << "," << y << ") " << hits << "/81\n";
        require(hits >= 50, "Insufficient matching object samples");
    };
    auto wood = [](int r,int g,int b) { return r > g && g > b && r > 45; };
    auto floor = [](int r,int g,int b) { return r > 50 && std::abs(r-b) < 15 && g > 50; };
    const auto front = capture("forward", initial);
    probe(front, initial, {-2.6f,0.9f,-6.5f}, "Left timber", 5.54f, wood);
    probe(front, initial, {2.5f,0.8f,-6.2f}, "Right timber", 5.34f, wood);
    probe(front, initial, {0.5f,0,-5}, "Front floor", 5, floor);
    probe(front, initial, {0.6f,3.65f,-6.5f}, "Light", 6.26f,
          [](int r,int g,int b) { return r > 240 && g > 230 && b > 190; });

    const auto back = capture("rear", rear);
    probe(back, rear, {2.4f,1,6.3f}, "Blue", 5.19f,
          [](int r,int g,int b) { return b > g && b > 2*r; });
    probe(back, rear, {-2.7f,0.85f,6.2f}, "Red", 5.4f,
          [](int r,int g,int b) { return r > 2*g && r > 2*b; });
    probe(back, rear, {0.5f,0,5}, "Rear floor", 5, floor);
    size_t changed = 0;
    for (size_t i = 0; i < front.size(); i += 3) {
        for (int c = 0; c < 3; ++c) {
            if (std::abs(front[i+c]-back[i+c]) > 15) {
                ++changed;
                break;
            }
        }
    }
    std::cout << "Changed front/rear pixels (>15): " << changed << "/" << count << '\n';
    require(changed > count/10, "Views too similar");
    const auto referenceDepth = depth;
    auto bits = [](GLenum point, GLenum key) {
        GLint value = 0;
        glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, point, key, &value);
        return value;
    };
    std::cout << "Window RGB/depth bits "
              << bits(GL_BACK_LEFT,GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE) << "/"
              << bits(GL_BACK_LEFT,GL_FRAMEBUFFER_ATTACHMENT_GREEN_SIZE) << "/"
              << bits(GL_BACK_LEFT,GL_FRAMEBUFFER_ATTACHMENT_BLUE_SIZE) << "/"
              << bits(GL_DEPTH,GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE) << '\n';
    target.resize(w,h);
    inspect(target,w,h);
    clearTarget(w,h);
    scene.render(rear, projection, camera.position);
    const auto full = read("full-rear", w,h,true);
    float maxDepth = 0;
    for (size_t i = 0; i < count; ++i)
        maxDepth = std::max(maxDepth, std::abs(depth[i]-referenceDepth[i]));
    std::cout << "Max depth difference " << maxDepth << '\n';
    require(maxDepth <= 1.f/16777215.f, "Depth difference exceeds one D24 step");
    compare(back, full, w, h);
    target.resize(640,240);
    camera.position = {5.8f,1.6f,0};
    camera.yaw = -138;
    camera.pitch = -6;
    capture("alternate", camera.view());
    camera.reset();
    auto panorama = [&](const char* name) {
        renderRear(scene, camera, target);
        return read(name, target.width(), target.height(), true);
    };
    const auto ids = inspect(target,640,240);
    target.resize(640,240);
    require(target.texture() == ids.color, "Redundant allocation");
    const auto native = panorama("native");
    // Reproject with the actual panoramic viewport and lens.
    const int windowW = w, windowH = h;
    w = target.width();
    h = target.height();
    projection = rearProjection(target);
    probe(native, rear, {2.4f,1,6.3f}, "Native blue left", 5.19f,
          [](int r,int g,int b) { return b > g && b > 2*r; });
    probe(native, rear, {-2.7f,0.85f,6.2f}, "Native red right", 5.4f,
          [](int r,int g,int b) { return r > 2*g && r > 2*b; });
    probe(native, rear, {0.5f,0,7}, "Native floor", 7, floor);
    auto different = [&](const char* name) {
        auto image = panorama(name);
        size_t differences = 0;
        for (size_t i = 0; i < image.size(); i += 3)
            differences += std::abs(image[i]-native[i]) > 15 ||
                           std::abs(image[i+1]-native[i+1]) > 15 ||
                           std::abs(image[i+2]-native[i+2]) > 15;
        std::cout << name << " changed (>15) " << differences << '\n';
        require(differences > image.size()/30, "Stale rear view");
        camera.reset();
    };
    camera.position.x += 1;
    different("moved");
    camera.yaw += 15;
    different("rotated");
    camera.pitch += 10;
    different("pitch");
    camera.zoom(10);
    compare(native, panorama("zoom"), 0);
    camera.reset();
    compare(native, panorama("reset"), 0);
    beginWindow(windowW,windowH);
    previewRear(target,windowW,windowH);
    const auto preview = read("preview",windowW,windowH,false,true);
    if (windowW == 1280 && windowH == 720) {
        require(preview[0] == 26 && preview.back() == 26, "Missing preview bars");
        // Compare each doubled texel block with its source, allowing linear filtering.
        double sum = 0;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                for (int c = 0; c < 3; ++c)
                    sum += std::abs(preview[((120+2*y)*windowW+2*x)*3+c]-native[(y*w+x)*3+c]);
        std::cout << "Preview mean sampling difference " << sum/native.size() << '\n';
        require(sum/native.size() < 5, "Incorrect blit");
    }
    auto reject = [&](int width, int height) {
        try {
            target.resize(width,height);
            require(false, "Invalid dimensions accepted");
        } catch (const std::invalid_argument&) {
            require(target.texture() == ids.color, "Lost valid target");
            inspect(target,w,h);
        }
    };
    reject(0,h);
    reject(w,0);
    reject(-1,h);
    reject(w,-1);
    reject(state(GL_MAX_TEXTURE_SIZE)+1,h);
    reject(w,state(GL_MAX_RENDERBUFFER_SIZE)+1);
    compare(native, panorama("retained"), 0);
    for (int i = 0; i < 3; ++i) {
        Handles last{};
        {
            Framebuffer scratch(320,120);
            for (auto size : {glm::ivec2(320,120), {1280,720}, {513,197}, {640,240}}) {
                scratch.resize(size.x,size.y);
                if (last.framebuffer) last.checkDeleted();
                last = inspect(scratch,size.x,size.y);
                renderRear(scene,camera,scratch);
                read("resize",size.x,size.y,true);
            }
        }
        last.checkDeleted();
        require(glGetError() == GL_NO_ERROR, "Lifecycle error");
    }
    beginWindow(windowW,windowH);
    previewRear(target,windowW,windowH);
    checkTarget(windowW,windowH,false);
    std::cout << "Framebuffer checks passed\n";
}
} // namespace smoke
