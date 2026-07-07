#version 330 core

layout(location=0) in vec3 pos;     /*  Absolute coordinates  */
layout(location=1) in vec3 offset;  /*  0 to 1 */
uniform vec2 scale;

out vec3 color_;

void main()
{
    const int divider=256;
    const int dividerSQ= 65536;
    const float dividerF=255.0;
    //vec2 scale2=vec2(0.3,0.3);
    gl_Position = vec4(pos.xy*scale + 2.0*offset.xy - 1.0, pos.z, 1.0);

    // Pick color based on instance ID
    int r =     gl_InstanceID              % divider;
    int g = int(gl_InstanceID / divider  ) % divider;
    int b = int(gl_InstanceID / dividerSQ) % divider;
    color_ = vec3(r, g, b)/dividerF;

}
