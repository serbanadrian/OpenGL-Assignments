#version 330 core
in vec2 texCoord;
out vec4 color;
uniform sampler2D rearViewTexture;
uniform bool flipHorizontal;

void main()
{
    vec2 uv = texCoord;
    if (flipHorizontal) uv.x = 1.0 - uv.x;
    color = texture(rearViewTexture, uv);
}
