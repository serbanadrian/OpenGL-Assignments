#pragma once

#include <cmath>

enum class Mode { Baseline = 1, StaticEmission = 2, Animated = 3 };

struct Animation {
    static constexpr double period = 4.0;
    static constexpr float scrollSpeed = 0.25f;
    Mode mode = Mode::Animated;
    bool maskEnabled = true;

    bool toggleMask()
    {
        if (mode == Mode::Baseline) return false;
        maskEnabled = !maskEnabled;
        return true;
    }

    bool paused = false;
    double seconds = 0.0;
    double lastUpdate = 0.0;

    // Account for elapsed time before each input transition as well as each frame.
    void update(double now)
    {
        if (mode == Mode::Animated && !paused) {
            seconds = std::fmod(seconds + (now - lastUpdate), period);
        }
        lastUpdate = now;
    }

    bool toggle()
    {
        if (mode != Mode::Animated) return false;
        paused = !paused;
        return true;
    }

    bool reset()
    {
        if (mode != Mode::Animated || seconds == 0.0) return false;
        seconds = 0.0;
        return true;
    }
};
