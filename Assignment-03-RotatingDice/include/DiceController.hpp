#pragma once

struct Arrows {
    bool up = false, down = false, left = false, right = false;
};

class DiceController {
public:
    static constexpr double initialX = 24, initialY = -34, initialDistance = 10.6;
    static constexpr double speedX = 24, speedY = 42, manualSpeed = 90;

    double x() const { return angleX; }
    double y() const { return angleY; }
    double distance() const { return requested; }
    bool automatic() const { return running; }

    void update(double seconds, Arrows keys = {});
    void toggle() { running = !running; }
    void reset();
    void zoom(double steps);

private:
    double angleX = initialX, angleY = initialY, requested = initialDistance;
    bool running = true, resetPending = false;
};
