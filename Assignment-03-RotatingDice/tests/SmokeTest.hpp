#pragma once
#include "Dice.hpp"

struct GLFWwindow;
void validateDice(GLFWwindow* window, const Dice& dice, const Shader& shader);
void validateController();
