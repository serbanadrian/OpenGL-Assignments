#version 330 core
in vec3 worldPosition, worldNormal;
in vec2 faceUV;
flat in int face;
out vec4 color;

uniform vec3 eye, light;
uniform float shininess;

float circle(vec2 center)
{
    float d = length(faceUV - center) - 0.095;
    float halfWidth = max(0.5 * fwidth(d), 0.000001);
    return 1.0 - smoothstep(-halfWidth, halfWidth, d);
}

void main()
{
    // Evaluate every derivative before selecting the pattern.
    float middle = circle(vec2(0.5));
    float diagonal = max(circle(vec2(0.25)), circle(vec2(0.75)));
    float other = max(circle(vec2(0.25,0.75)), circle(vec2(0.75,0.25)));
    float sides = max(circle(vec2(0.25,0.5)), circle(vec2(0.75,0.5)));
    float pip = (face % 2 == 1) ? middle : 0.0;
    if (face >= 2) pip = max(pip, diagonal);
    if (face >= 4) pip = max(pip, other);
    if (face == 6) pip = max(pip, sides);

    vec3 n = normalize(worldNormal);
    vec3 l = normalize(light - worldPosition);
    vec3 v = normalize(eye - worldPosition);
    float diffuse = max(dot(n,l), 0.0);
    float specular = diffuse > 0.0
        ? pow(max(dot(reflect(-l,n),v),0.0), shininess) : 0.0;
    vec3 albedo = mix(vec3(0.95,0.95,0.93), vec3(0.025), pip);
    vec3 lit = albedo * (0.38 + 0.62 * diffuse);
    color = vec4(lit + vec3(mix(0.18,0.03,pip) * specular), 1.0);
}
