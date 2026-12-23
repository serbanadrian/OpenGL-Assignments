#version 330 core
in vec2 texCoord;
out vec4 color;
uniform sampler2D rearViewTexture;
uniform bool flipHorizontal;
uniform vec3 frame; // viewport width, height and wall thickness in pixels
uniform float radius;

float roundedBox(vec2 p, vec2 halfSize, float r)
{
    vec2 q = abs(p) - halfSize + r;
    return length(max(q, vec2(0))) + min(max(q.x, q.y), 0.0) - r;
}

vec3 rear(vec2 uv)
{
    if (flipHorizontal) uv.x = 1.0 - uv.x;
    return texture(rearViewTexture, uv).rgb;
}

void main()
{
    float wall = frame.z;
    if (wall == 0.0) {
        color = vec4(rear(texCoord), 1.0);
        return;
    }

    vec2 p = (texCoord - 0.5) * frame.xy;
    vec2 halfImage = frame.xy * 0.5 - wall;
    // Concentric corner arcs make the outer distance inner - wall.
    float inner = roundedBox(p, halfImage, radius);
    float outer = inner - wall;
    float glass = 1.0 - smoothstep(-0.5, 0.5, inner);
    float coverage = 1.0 - smoothstep(-0.5, 0.5, outer);

    vec3 plastic = mix(vec3(0.055,0.061,0.070), vec3(0.185,0.20,0.22), texCoord.y);
    float highlight = 1.0 - smoothstep(0.0, 1.2, abs(outer + 1.5));
    plastic += 0.16 * highlight * smoothstep(0.65, 1.0, texCoord.y);
    float rim = 1.0 - smoothstep(0.5, 2.0, inner);
    plastic = mix(plastic, vec3(0.026,0.030,0.035), rim);
    vec3 image = rear(p / (2.0 * halfImage) + 0.5);
    color = vec4(mix(plastic, image, glass), coverage);
}
