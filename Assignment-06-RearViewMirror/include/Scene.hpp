#pragma once

#include "Cube.hpp"
#include "Shader.hpp"
#include <vector>

class Scene {
public:
    Scene();
    void render(const glm::mat4& view, const glm::mat4& projection,
                const glm::vec3& cameraPosition) const;

private:
    struct Material {
        glm::vec3 tint;
        float specular, shininess;
        const Texture* texture = nullptr;
    };
    struct Object {
        glm::mat4 model;
        Material material;
        bool floor, marker;
    };

    Shader shader{"shaders/scene.vert", "shaders/scene.frag"};
    Cube cube;
    Texture wood{"assets/textures/crate.png"};
    Texture concrete{"assets/textures/concrete.png"};
    std::vector<Object> objects;
};
