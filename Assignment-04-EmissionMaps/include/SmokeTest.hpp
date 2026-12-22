#pragma once

#include <glad/glad.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace smoke {
using Frame = std::vector<unsigned char>;

inline Frame read(int width, int height)
{
    Frame pixels(size_t(width) * height * 3);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    return pixels;
}

inline void save(const Frame& pixels, int width, int height, const char* name)
{
    std::filesystem::create_directories("build/phase3");
    std::ofstream file(std::filesystem::path("build/phase3") / name, std::ios::binary);
    file.exceptions(std::ios::failbit | std::ios::badbit);
    file << "P6\n" << width << " " << height << "\n255\n";
    for (int y = height - 1; y >= 0; --y) {
        file.write(reinterpret_cast<const char*>(pixels.data() + y * width * 3), width * 3);
    }
    file.close();
}

inline void compare(const Frame& base, const Frame& emission, const Frame& dark,
                    const Frame& isolated, const Frame& zero, const Frame& restored)
{
    constexpr int tolerance = 2;
    size_t container = 0, lamp = 0, background = 0, changed = 0, lit = 0;
    int outsideError = 0, restoreError = 0, zeroError = 0, additiveError = 0;
    for (size_t i = 0; i < base.size(); i += 3) {
        // With all Phong terms off the container is black, lamp white and clear color gray.
        const bool onCube = dark[i] < 3 && dark[i+1] < 3 && dark[i+2] < 3;
        const bool onLamp = dark[i] > 252 && dark[i+1] > 252 && dark[i+2] > 252;
        if (onCube) ++container;
        else if (onLamp) ++lamp;
        else ++background;

        int delta = 0, brightness = 0;
        for (size_t j = i; j < i + 3; ++j) {
            delta = std::max(delta, int(emission[j]) - base[j]);
            brightness = std::max(brightness, int(base[j]));
            restoreError = std::max(restoreError, std::abs(restored[j] - base[j]));
            zeroError = std::max(zeroError, std::abs(zero[j] - base[j]));
            if (onCube) {
                const int expected = std::min(255, base[j] + isolated[j]);
                additiveError = std::max(additiveError, std::abs(expected - emission[j]));
            } else {
                outsideError = std::max({outsideError, std::abs(emission[j] - base[j]),
                                         std::abs(isolated[j] - dark[j]), std::abs(base[j] - dark[j])});
            }
        }
        if (onCube && delta > 8) ++changed;
        if (onCube && brightness > 8) ++lit;
    }
    std::cout << "Container / lamp / background pixels: " << container << " / " << lamp
              << " / " << background << "\nLit container: " << lit << ", increased >8: " << changed
              << "\nMax RGB errors (outside, restored, zero, additive): " << outsideError
              << ", " << restoreError << ", " << zeroError << ", " << additiveError << '\n';
    if (!lamp || !background || container < base.size() / 300 || lit < container / 2 ||
        changed < container / 100 || std::max({outsideError, restoreError, zeroError, additiveError}) > tolerance) {
        throw std::runtime_error("Static emission framebuffer comparison failed");
    }
}
} // namespace smoke
