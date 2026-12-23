#include "DiceController.hpp"
#include <algorithm>
#include <cmath>

void DiceController::update(double seconds, Arrows keys)
{
    // Present the reset pose once even if an arrow is still held.
    if (resetPending) {
        resetPending = false;
        return;
    }
    if (!std::isfinite(seconds) || seconds <= 0) return;
    const double dt = std::min(seconds, 0.1);
    const double dx = (running ? speedX : 0) + manualSpeed * (keys.up - keys.down);
    const double dy = (running ? speedY : 0) + manualSpeed * (keys.right - keys.left);
    angleX = std::remainder(angleX + dt * dx, 360.0);
    angleY = std::remainder(angleY + dt * dy, 360.0);
}

void DiceController::reset()
{
    angleX = initialX;
    angleY = initialY;
    requested = initialDistance;
    resetPending = true;
}

void DiceController::zoom(double steps)
{
    if (!resetPending && std::isfinite(steps))
        requested = std::clamp(requested - 0.8 * steps, 6.5, 18.0);
}
