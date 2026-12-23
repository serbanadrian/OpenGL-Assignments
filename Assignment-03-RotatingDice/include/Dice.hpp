#pragma once
#include "Shader.hpp"
#include "DiceController.hpp"

struct Vertex {
    glm::vec3 position, normal;
    glm::vec2 uv;
    GLint face;
};

class Dice {
public:
    Dice();
    ~Dice();
    Dice(const Dice&) = delete;
    Dice& operator=(const Dice&) = delete;
    void draw() const;
    GLuint arrayId() const { return vao; }
    GLuint bufferId() const { return vbo; }

private:
    GLuint vao = 0, vbo = 0;
};

struct View {
    glm::mat4 model, view, projection;
    glm::vec3 eye;
};

View presentation(int width, int height, const DiceController& controller = {});
void renderDice(const Dice& dice, const Shader& shader, const View& state, int width, int height);
