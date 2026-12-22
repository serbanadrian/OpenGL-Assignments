#pragma once

#include "Animation.hpp"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <cstdlib>
#include <string>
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
    std::filesystem::create_directories("build/phase4");
    std::ofstream file(std::filesystem::path("build/phase4") / name, std::ios::binary);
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

inline void require(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

inline void checkClock()
{
    Animation clock;
    clock.update(1);
    clock.toggle();
    clock.update(10);
    require(clock.seconds == 1, "Pause failed");
    clock.mode = Mode::Baseline;
    require(!clock.reset() && !clock.toggle(), "Inactive controls changed state");
    clock.update(15);
    clock.mode = Mode::Animated;
    require(clock.paused && clock.seconds == 1, "Paused state lost");
    clock.toggle();
    clock.update(15.5);
    require(clock.seconds == 1.5, "Resume jumped");
    for (Mode mode : {Mode::Baseline, Mode::StaticEmission}) {
        clock.mode = mode;
        clock.update(clock.lastUpdate + 3);
        require(clock.seconds == 1.5, "Inactive clock advanced");
    }
    clock.mode = Mode::Animated;
    clock.toggle();
    clock.reset();
    require(clock.seconds == 0 && clock.paused, "Paused reset failed");
    clock.toggle();
    clock.update(clock.lastUpdate + 1);
    clock.reset();
    require(clock.seconds == 0 && !clock.paused, "Running reset failed");
    Animation single, stepped;
    single.update(1000001.25);
    for (int i = 1; i <= 315; ++i) stepped.update(i / 60.0);
    require(std::abs(single.seconds - stepped.seconds) < 1e-9 &&
            single.seconds == 1.25, "Clock depends on frame rate");
    std::cout << "Clock checks passed\n";
}

inline int maxError(const Frame& a, const Frame& b)
{
    int error = 0;
    for (size_t j = 0; j < a.size(); ++j)
        error = std::max(error, std::abs(a[j] - b[j]));
    return error;
}

inline void reference(const Frame& frame, int w, int h, const char* name)
{
    auto path = std::filesystem::path("build/phase3") / name;
    if (!std::filesystem::exists(path)) {
        std::cout << "Reference unavailable: " << path << '\n';
        return;
    }
    std::ifstream file(path, std::ios::binary);
    std::string format;
    int width, height, limit;
    require((file >> format >> width >> height >> limit) && format == "P6" &&
            width == w && height == h && limit == 255 && file.get() == '\n',
            "Invalid or incompatible Phase 3 reference");
    Frame pixels(frame.size());
    for (int y = h - 1; y >= 0; --y)
        file.read(reinterpret_cast<char*>(pixels.data() + y * w * 3), w * 3);
    const int error = maxError(pixels, frame);
    std::cout << name << " reference max error: " << error << '\n';
    require(file.good() && error == 0, "Phase 3 regression");
}

// Predict the lit result from the unlit, full-strength pattern. Quantize only
// after scaling and adding, allowing two levels for independent RGB8 rounding.
inline size_t checkSum(const Frame& frame, const Frame& base, const Frame& dark,
                       const Frame& pattern, double factor, int& worst)
{
    size_t changed = 0;
    for (size_t i = 0; i < frame.size(); i += 3) {
        const bool cube = dark[i] < 3 && dark[i+1] < 3 && dark[i+2] < 3;
        int delta = 0;
        for (size_t j = i; j < i + 3; ++j) {
            const int expected = cube ? std::min(255, base[j] + int(std::round(pattern[j] * factor)))
                                      : base[j];
            const int error = std::abs(expected - frame[j]);
            require(cube || error == 0, "Lamp or background changed");
            worst = std::max(worst, error);
            delta = std::max(delta, int(frame[j]) - base[j]);
        }
        if (delta > 8) ++changed;
    }
    require(worst <= 2, "Unexpected emission or Phong contribution");
    return changed;
}

// Compare projected front-face points at t=1 with the source at t=0.
inline void checkDirection(const Frame& original, const Frame& shifted, int w, int h,
                           const glm::mat4& viewProjection)
{
    auto green = [&](const Frame& frame, float u, float v) {
        const auto clip = viewProjection * glm::vec4(u - 0.5f, v - 0.5f, 0.5f, 1);
        int x = int((clip.x / clip.w + 1) * 0.5f * w);
        int y = int((clip.y / clip.w + 1) * 0.5f * h);
        require(x >= 0 && x < w && y >= 0 && y < h, "Front face outside test view");
        return frame[(y * w + x) * 3 + 1];
    };
    auto meanError = [&](float du, float dv) {
        double total = 0;
        for (int i = 10; i <= 90; ++i) {
            for (int j = 5; j < 95; ++j) {
                float u = i / 100.0f, v = j / 100.0f;
                float sampleV = v + dv;
                sampleV -= std::floor(sampleV);
                total += std::abs(green(shifted, u, v) - green(original, u + du, sampleV));
            }
        }
        return total / (81 * 90);
    };
    const double expected = meanError(0, 0.25f);
    const double alternative = std::min({meanError(0, 0), meanError(0, -0.25f),
                                         meanError(-0.03f, 0.25f), meanError(0.03f, 0.25f)});
    std::cout << "UV mean green error (expected / nearest alternative): "
              << expected << " / " << alternative << '\n';
    require(expected < alternative * 0.75, "Unexpected scroll direction or horizontal drift");
}

template<class Capture>
void validate(Capture capture, int w, int h, float power, const glm::mat4& viewProjection)
{
    checkClock();
    const glm::vec3 on(1.0f), off(0.0f);
    const auto base = capture(Mode::Baseline, power, on);
    const auto fixed = capture(Mode::StaticEmission, power, on);
    reference(base, w, h, "baseline.ppm");
    reference(fixed, w, h, "static.ppm");
    const auto dark = capture(Mode::Baseline, power, off);
    const auto isolated = capture(Mode::StaticEmission, power, off);
    const auto zero = capture(Mode::StaticEmission, 0, on);
    const auto restored = capture(Mode::Baseline, power, on);
    compare(base, fixed, dark, isolated, zero, restored);
    save(base, w, h, "baseline.ppm");
    save(fixed, w, h, "static.ppm");
    save(isolated, w, h, "isolated.ppm");

    int worst = 0;
    Frame quarter;
    for (int t = 0; t <= 4; ++t) {
        const double factor = (t == 2) ? 0 : (t % 2 ? 0.5 : 1);
        const auto pattern = capture(Mode::Animated, power, off, t, Animation::scrollSpeed, false);
        const auto scroll = capture(Mode::Animated, power, on, t, Animation::scrollSpeed, false);
        const auto animated = capture(Mode::Animated, power, on, t);
        const auto unlit = capture(Mode::Animated, power, off, t);
        const auto fade = capture(Mode::Animated, power, on, t, 0);
        checkSum(scroll, base, dark, pattern, 1, worst);
        checkSum(unlit, dark, dark, pattern, factor, worst);
        checkSum(fade, base, dark, isolated, factor, worst);
        const auto brighter = checkSum(animated, base, dark, pattern, factor, worst);
        size_t shifted = 0, different = 0;
        for (size_t i = 1; i < scroll.size(); i += 3) {
            if (std::abs(scroll[i] - fixed[i]) > 8) ++shifted;
            if (t == 3 && std::abs(animated[i] - quarter[i]) > 8) ++different;
        }
        std::cout << "t=" << t << " brighter=" << brighter << " shifted=" << shifted
                  << " max vs static=" << maxError(animated, fixed)
                  << " max vs baseline=" << maxError(animated, base) << '\n';
        if (t == 0 || t == 4) {
            require(maxError(animated, fixed) <= 2 && maxError(scroll, fixed) <= 2 &&
                    maxError(fade, fixed) <= 2, "Cycle endpoint mismatch");
        } else {
            require(shifted > 1000, "Insufficient scrolling");
        }
        if (t == 1) quarter = animated;
        if (t == 2) require(maxError(animated, base) <= 2, "Minimum mismatch");
        if (t == 3) {
            std::cout << "Quarter vs three-quarter changed green pixels: " << different << '\n';
            require(different > 1000, "Intermediate frames too similar");
        }
        if (factor > 0) require(brighter > 1000, "Emission missing");
        save(animated, w, h, ("animated-" + std::to_string(t) + ".ppm").c_str());
        if (t == 1) {
            checkDirection(isolated, pattern, w, h, viewProjection);
            save(unlit, w, h, "animated-unlit.ppm");
            save(pattern, w, h, "scroll-only.ppm");
        }
    }

    // Sample the cosine independently between the five key frames.
    for (int i = 1; i < 16; ++i) {
        double seconds = i / 4.0;
        double factor = 0.5 + 0.5 * std::cos(6.28318530718 * seconds / Animation::period);
        checkSum(capture(Mode::Animated, power, on, seconds, 0), base, dark, isolated, factor, worst);
    }
    std::cout << "Maximum animated / scroll / fade RGB error: " << worst << '\n';
    if (std::getenv("EMISSION_PREVIEW")) {
        for (int i = 0; i < 48; ++i) {
            const auto frame = capture(Mode::Animated, power, on, i / 12.0);
            save(frame, w, h, ("preview-" + std::to_string(i) + ".ppm").c_str());
        }
    }
    require(maxError(capture(Mode::StaticEmission, power, on), fixed) == 0 &&
            maxError(capture(Mode::Baseline, power, on), base) == 0, "Mode restoration failed");
}
} // namespace smoke
