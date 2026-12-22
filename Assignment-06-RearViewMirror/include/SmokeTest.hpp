#pragma once

#include "Camera.hpp"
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

    std::filesystem::create_directories("build/phase1");
    const auto projection = glm::perspective(glm::radians(camera.fov), float(w)/h, 0.1f, 80.f);
    const size_t count = size_t(w) * h;
    std::vector<float> depth(count);
    auto capture = [&](const char* name, const glm::mat4& view) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        scene.render(view, projection, camera.position);
        Image rgb(3 * count);
        glReadBuffer(GL_BACK);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
        glReadPixels(0, 0, w, h, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        require(glGetError() == GL_NO_ERROR, "GL error drawing or reading frame");
        size_t covered = 0;
        for (auto z : depth) covered += z < 1;
        auto range = std::minmax_element(rgb.begin(), rgb.end());
        std::cout << name << " " << w << "x" << h << " depth pixels " << covered
                  << ", RGB range " << int(*range.first) << "-" << int(*range.second) << '\n';
        require(covered > count/2 && *range.second - *range.first > 60, "Empty scene");
        std::ofstream file(std::string("build/phase1/") + name + ".ppm", std::ios::binary);
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file << "P6\n" << w << ' ' << h << "\n255\n";
        for (int y = h-1; y >= 0; --y)
            file.write(reinterpret_cast<const char*>(rgb.data() + size_t(y)*w*3), w*3);
        file.close();
        return rgb;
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
    camera.position = {5.8f,1.6f,0};
    camera.yaw = -138;
    camera.pitch = -6;
    capture("alternate", camera.view());
}
} // namespace smoke
