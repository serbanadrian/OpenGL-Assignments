#version 330 core
struct Material {
    sampler2D diffuse;
    sampler2D specular;
    sampler2D emission;
    float emissionIntensity;
    float shininess;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

uniform Material material;
uniform Light light;
uniform int mode;
uniform float animationPhase; // One turn per cycle
uniform float scrollCycles;
uniform bool fadeEnabled;
uniform bool emissionMaskEnabled;
uniform vec3 cameraPosition;

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 texCoord;
out vec4 color;

vec3 emissionColor()
{
    if (mode == 1) return vec3(0.0);
    vec2 uv = texCoord;
    float intensity = material.emissionIntensity;
    if (mode == 3) {
        uv.y += scrollCycles * animationPhase;
        if (fadeEnabled) {
            intensity *= 0.5 + 0.5 * cos(6.28318530718 * animationPhase);
        }
    }
    float coverage = 1.0;
    if (emissionMaskEnabled) {
        // Level zero keeps the thin material boundary independent of Phong mip levels.
        float reflectivity = textureLod(material.specular, texCoord, 0.0).r;
        coverage = 1.0 - smoothstep(0.0, 12.0 / 255.0, reflectivity);
    }
    return texture(material.emission, uv).rgb * intensity * coverage;
}

void main()
{
    vec3 N = normalize(worldNormal);
    vec3 L = normalize(light.position - worldPosition);
    vec3 V = normalize(cameraPosition - worldPosition);
    vec3 R = reflect(-L, N);

    vec3 base = texture(material.diffuse, texCoord).rgb;
    vec3 mask = texture(material.specular, texCoord).rgb;
    float lambert = max(dot(N, L), 0.0);
    float highlight = lambert > 0.0 ? pow(max(dot(V, R), 0.0), material.shininess) : 0.0;
    vec3 ambient = light.ambient * base;
    vec3 diffuse = light.diffuse * lambert * base;
    vec3 specular = light.specular * highlight * mask;
    vec3 emission = emissionColor();
    color = vec4(ambient + diffuse + specular + emission, 1.0);
}
