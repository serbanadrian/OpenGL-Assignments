#pragma once

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

struct Camera {
    glm::vec3 position{0, 1.6f, 0};
    float yaw = -90, pitch = 0, fov = 45;
    static constexpr glm::vec3 worldUp{0, 1, 0};

    glm::vec3 forward() const
    {
        const float y = glm::radians(yaw), p = glm::radians(pitch);
        return {std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)};
    }

    glm::vec3 right() const { return glm::normalize(glm::cross(forward(), worldUp)); }
    glm::vec3 up() const { return glm::cross(right(), forward()); }
    glm::mat4 view() const { return glm::lookAt(position, position + forward(), up()); }
    glm::mat4 rearView() const { return glm::lookAt(position, position - forward(), up()); }

    void reset() { *this = Camera{}; }

    void move(float ahead, float sideways, float dt)
    {
        const auto axis = right();
        auto direction = glm::cross(worldUp, axis) * ahead + axis * sideways;
        if (glm::length(direction) > 0) {
            position += glm::normalize(direction) * (3.5f * std::clamp(dt, 0.0f, 0.05f));
        }
    }

    void look(double x, double y)
    {
        if (tracking) {
            yaw = std::remainder(yaw + float(x - lastX) * 0.1f, 360.0f);
            pitch = std::clamp(pitch + float(lastY - y) * 0.1f, -89.0f, 89.0f);
        }
        tracking = true;
        lastX = x;
        lastY = y;
    }

    void zoom(double steps) { fov = std::clamp(fov - float(steps), 20.0f, 75.0f); }
    void discardMouseDelta() { tracking = false; }

private:
    bool tracking = false;
    double lastX = 0, lastY = 0;
};
