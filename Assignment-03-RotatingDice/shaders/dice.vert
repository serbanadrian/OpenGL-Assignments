#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in int id;

uniform mat4 model, view, projection;
out vec3 worldPosition, worldNormal;
out vec2 faceUV;
flat out int face;

void main()
{
    vec4 world = model * vec4(position, 1.0);
    worldPosition = world.xyz;
    worldNormal = transpose(inverse(mat3(model))) * normal;
    faceUV = uv;
    face = id;
    gl_Position = projection * view * world;
}
