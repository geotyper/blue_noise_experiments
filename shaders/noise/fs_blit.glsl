#version 330 core

layout (location=0) out vec4 color;
in vec2 pos_;  /* 0 to 1 range */

uniform sampler2D tex;

float rand(float a, float b)
{
    return fract(sin(a*12.9898 + b*78.233) * 43758.5453);
  //  float t = 12.9898*a + 78.233*b;
  //  return fract((123.0+t) * sin(t));
}

void main()
{
    vec4 t = texture(tex, pos_);
    vec3 rgb = vec3(rand(t.z, t.y), rand(t.y, t.z), rand(t.z - t.y, t.z));
    color = vec4(0.5 + 0.5*rgb, 1.0);
}
