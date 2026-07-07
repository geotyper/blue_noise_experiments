#version 330 core

layout ( location=0) out vec4 color;
in vec2 pos_;
in vec2 uv_;

uniform sampler2D color_img;
uniform bool use_color;

float rand(float a, float b)
{
    return fract(sin(a*12.9898 + b*78.233) * 43758.5453);
}

void main()
{
    vec2 t=pos_;
    if (use_color) {
        color = texture(color_img, uv_);
    } else {
        color = vec4(0.05, 0.057, 0.057, 1.0);
    }
}
