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
uniform bool emissionEnabled;
uniform vec3 cameraPosition;

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 texCoord;
out vec4 color;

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
    vec3 emission = vec3(0.0);
    if (emissionEnabled) {
        emission = texture(material.emission, texCoord).rgb * material.emissionIntensity;
    }
    color = vec4(ambient + diffuse + specular + emission, 1.0);
}
