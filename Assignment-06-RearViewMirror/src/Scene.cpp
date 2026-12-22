#include "Scene.hpp"
#include <glm/gtc/matrix_transform.hpp>

namespace {
constexpr glm::vec3 light{0.6f, 3.65f, -6.5f};
}

Scene::Scene()
{
    auto add = [&](glm::vec3 center, glm::vec3 size, Material material,
                   float yaw = 0, bool floor = false, bool marker = false) {
        auto model = glm::translate(glm::mat4(1), center);
        model = glm::rotate(model, glm::radians(yaw), glm::vec3(0, 1, 0));
        objects.push_back({glm::scale(model, size), material, floor, marker});
    };

    const Material steel{{0.18f, 0.25f, 0.31f}, 0.22f, 48};
    const Material wall{{0.62f, 0.70f, 0.74f}, 0.06f, 24};
    const Material safety{{1.0f, 0.67f, 0.13f}, 0.12f, 32};
    // The top face of the scaled mesh lies at y = 0.
    add({0,-0.5f,0}, {24,1,24}, {{1,1,1}, 0.11f, 24, &concrete}, 0, true);
    add({0,6,0}, {20,0.2f,24}, steel);
    for (float sign : {-1.0f, 1.0f}) {
        add({sign*10,3,0}, {0.2f,6,24}, wall);
        add({0,3,sign*12}, {20,6,0.2f}, wall);
        add({sign*1.35f,0,0}, {0.08f,0.008f,23.8f}, safety);
        // Shutter, horizontal slats and protective uprights at each end.
        add({0,2,sign*11.8f}, {5,4,0.12f}, steel);
        for (int i = 0; i < 16; ++i)
            add({0,0.125f+i*0.25f,sign*11.7f}, {4.9f,0.226f,0.08f},
                {{0.39f,0.47f,0.52f}, 0.18f, 32});
        for (float x : {-2.7f, 2.7f}) {
            add({x,2.1f,sign*11.65f}, {0.32f,4.2f,0.3f}, steel);
            add({x,0.6f,sign*11.43f}, {0.35f,1.2f,0.18f}, safety);
        }
        add({0,4.2f,sign*11.65f}, {5.7f,0.22f,0.3f}, steel);
        for (float x : {-8.f,-5.f,5.f,8.f})
            add({x,3,sign*11.7f}, {0.22f,6,0.35f}, steel);
    }

    const Material timber{{1,1,1}, 0.075f, 20, &wood};
    const Material blue{{0.23f,0.91f,2.15f}, 0.13f, 32, &wood};
    const Material red{{1.05f,0.38f,0.32f}, 0.13f, 32, &wood};
    add({-2.6f,0.9f,-6.5f}, glm::vec3(1.8f), timber, -8);
    add({-2.6f,2.5f,-6.5f}, glm::vec3(1.4f), timber, 12);
    add({2.5f,0.8f,-6.2f}, glm::vec3(1.6f), timber, 9);
    add({4.8f,1,-8.5f}, glm::vec3(2), timber, 8);
    add({-5.8f,0.75f,-9}, glm::vec3(1.5f), timber, -12);
    add({2.4f,1,6.3f}, glm::vec3(2), blue, -12);
    add({-2.7f,0.85f,6.2f}, glm::vec3(1.7f), red, 18);
    add({-2.7f,2.4f,6.2f}, glm::vec3(1.4f), red, 6);
    add({5,0.8f,9}, glm::vec3(1.6f), timber, 24);

    add({light.x,4.85f,light.z}, {0.04f,2.2f,0.04f}, steel);
    add({light.x,3.8f,light.z}, {1.5f,0.12f,0.59f}, steel);
    add(light, {1.36f,0.18f,0.48f}, {{1,0.96f,0.81f},0,1}, 0, false, true);
}

void Scene::render(const glm::mat4& view, const glm::mat4& projection,
                   const glm::vec3& cameraPosition) const
{
    shader.use();
    shader.set("view", view);
    shader.set("projection", projection);
    shader.set("cameraPosition", cameraPosition);
    shader.set("lightPosition", light);
    shader.set("surface", 0);
    for (const Object& object : objects) {
        const auto& m = object.material;
        shader.set("model", object.model);
        shader.set("tint", m.tint);
        shader.set("reflectivity", m.specular);
        shader.set("shininess", m.shininess);
        shader.set("marker", int(object.marker));
        shader.set("textured", int(m.texture != nullptr));
        shader.set("repeats", object.floor ? 12.0f : 1.0f);
        if (m.texture) m.texture->bind();
        cube.draw(object.floor);
    }
    glUseProgram(0);
}
