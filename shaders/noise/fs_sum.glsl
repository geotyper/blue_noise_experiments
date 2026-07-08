#version 330 core

layout (pixel_center_integer) in vec4 gl_FragCoord;
out vec4 color;

uniform sampler2D voronoi;
uniform sampler2D img;
uniform bool dark_background;

void main()
{
    const float divider=256.0;
    const float dividerSQ=65536.0;
    const float dividerF=255.0;

    int cell_index = int(gl_FragCoord.x);
    ivec2 voronoi_tex_size = textureSize(voronoi, 0);
    vec4 sum = vec4(0.0);

    // Iterate over all columns of the source image, accumulating a
    // weighted sum of the pixels that match our index
    for (int x=0; x < voronoi_tex_size.x; x++)
    {
        ivec2 coord = ivec2(x, gl_FragCoord.y);
        vec4 t = texelFetch(voronoi, coord, 0);
        int i = int(dividerF * (t.r + (t.g * divider) + (t.b * dividerSQ)) + 0.5);

        if (i == cell_index)
        {
            float intensity = texelFetch(img, coord, 0)[0];
            float weight = dark_background ? intensity : (1.0 - intensity);
            weight = 0.001 + 0.999 * weight;
            vec2 normalized_coord = (vec2(coord) + 0.5) / vec2(voronoi_tex_size);
            sum.xy += normalized_coord * weight;
            sum.w  += weight;
            sum.z  += 1.0;
        }
    }

    color = sum;
}
