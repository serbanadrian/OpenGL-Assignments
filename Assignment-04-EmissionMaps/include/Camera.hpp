#pragma once

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

struct Camera {
    glm::vec3 position{-1.6f, 1.15f, 3.6f};
    float yaw = -62.0f;
    float pitch = -14.0f;
    float fov = 45.0f;
    double lastX = 0, lastY = 0;
    bool firstMove = true;

    glm::vec3 forward() const
    {
        const float y = glm::radians(yaw);
        const float p = glm::radians(pitch);
        return {std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)};
    }

    void move(GLFWwindow* window, float dt)
    {
        const auto pressed = [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
        const glm::vec3 front = forward();
        const glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0, 1, 0)));
        glm::vec3 direction = front * float(pressed(GLFW_KEY_W) - pressed(GLFW_KEY_S))
                            + right * float(pressed(GLFW_KEY_D) - pressed(GLFW_KEY_A));
        if (glm::length(direction) > 0) {
            position += glm::normalize(direction) * (2.5f * dt);
        }
    }

    void look(double x, double y)
    {
        if (!firstMove) {
            yaw += float(x - lastX) * 0.1f;
            pitch = std::clamp(pitch + float(lastY - y) * 0.1f, -89.0f, 89.0f);
        }
        firstMove = false;
        lastX = x;
        lastY = y;
    }
};
