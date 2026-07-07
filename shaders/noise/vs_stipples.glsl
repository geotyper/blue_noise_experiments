#version 460

layout(location=0) in vec2 pos;     /*  Absolute coordinates  */
layout(location=1) in vec3 offset;  /*  0 to 1 */

/*  Seperate radii to compensate for window aspect ratio  */
uniform vec2 radius;
out vec2 pos_;
out vec2 uv_;

void main()
{
    vec2 radius2=radius;
    //vec2 radius2=vec2(0.01,0.01);
    vec2 scaled = vec2(pos.x * radius.x, pos.y * radius.y)* (offset.z);
    gl_Position = vec4(scaled + 2.0*offset.xy - 1.0, 0.0, 1.0);
    pos_=pos;
    uv_ = offset.xy;
}
