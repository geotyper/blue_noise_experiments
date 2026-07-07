#version 330 core

layout (location=0) in uint index;
layout (location=1) in vec3 old_pos;
out vec3 pos;

uniform sampler2D summed;

void main()
{
    ivec2 tex_size = textureSize(summed, 0);
    pos = vec3(0.0, 0.0, 0.0);
    float weight = 0.0;
    float count = 0.0;
    
    for (int y=0; y < tex_size.y; y++)
    {
        vec4 t = texelFetch(summed, ivec2(index, y), 0);
        pos.xy += t.xy;
        weight += t.w;
        count  += t.z;
    }

    if (weight > 0.00001)
    {
        vec2 c_pos = pos.xy / weight;
        pos.xy = mix(old_pos.xy, c_pos, 0.7); // Damping factor to prevent limit cycles (orbiting)
        pos.z = 1.5 * weight / count;
    }
    else
    {
        pos.xy = old_pos.xy;
        pos.z = 0.0; // Hide the stipple by setting its size to 0
    }
}
