#pragma once
#include "Camera.hpp"
#include "Mirror.hpp"
#include <GLFW/glfw3.h>

inline void handleKey(Camera& camera, MirrorSettings& mirror, int key, int action)
{
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_M) mirror.toggleVisibility();
    if (key == GLFW_KEY_F) mirror.toggleFlip();
    if (key == GLFW_KEY_B) mirror.toggleStyle();
    if (key == GLFW_KEY_R) camera.reset();
}
