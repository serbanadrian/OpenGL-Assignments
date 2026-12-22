#version 330 core
in vec3 worldPosition;
in vec3 worldNormal;
in vec2 texCoord;
out vec4 color;

uniform sampler2D surface;
uniform vec3 tint, cameraPosition, lightPosition;
uniform float reflectivity, shininess;
uniform bool textured, marker;

void main()
{
    if (marker) {
        color = vec4(tint, 1.0);
        return;
    }
    vec3 base = tint;
    if (textured) base *= texture(surface, texCoord).rgb;
    vec3 N = normalize(worldNormal);
    vec3 L = normalize(lightPosition - worldPosition);
    vec3 V = normalize(cameraPosition - worldPosition);
    float diffuse = max(dot(N, L), 0.0);
    float highlight = diffuse > 0.0
        ? pow(max(dot(reflect(-L, N), V), 0.0), shininess) : 0.0;
    vec3 lit = base * (0.50 + 0.57 * diffuse) + vec3(reflectivity * highlight);
    color = vec4(lit, 1.0);
}
