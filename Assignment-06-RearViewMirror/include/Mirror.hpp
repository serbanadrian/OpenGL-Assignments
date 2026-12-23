#pragma once
#include "Shader.hpp"

struct MirrorSettings {
    bool visible = true;
    bool refined = true;
    void toggleStyle() { refined = !refined; }
    bool flip = true;
    void toggleVisibility() { visible = !visible; }
    void toggleFlip() { flip = !flip; }
};

struct Rect {
    int x, y, width, height;
};

Rect mirrorLayout(int width, int height);

struct Housing {
    Rect outer;
    int thickness, radius;
};

Housing housingFor(Rect image);

class Mirror {
public:
    Mirror();
    ~Mirror();
    Mirror(const Mirror&) = delete;
    Mirror& operator=(const Mirror&) = delete;

    void draw(GLuint texture, int width, int height, Rect area, MirrorSettings settings) const;

private:
    Shader shader{"shaders/mirror.vert", "shaders/mirror.frag"};
    GLuint vao = 0, vbo = 0;
    friend struct MirrorProbe;
};
