#include "solver.hpp"
#include <cstring>

Solver::Solver()
{
    std::memset(&dataProcessor, 0, sizeof(dataProcessor));
    quad_vao = 0;
    blit_program = 0;
    current_texture_id = 0;
    current_dark_background = false;
}

void Solver::cleanup()
{
    // Clean up Voronoi resources
    if (dataProcessor.voronoi.vao) {
        GLint vboId = 0;
        glBindVertexArray(dataProcessor.voronoi.vao);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &vboId);
        glBindVertexArray(0);
        if (vboId > 0) {
            GLuint uVboId = static_cast<GLuint>(vboId);
            glDeleteBuffers(1, &uVboId);
        }
        glDeleteVertexArrays(1, &dataProcessor.voronoi.vao);
        dataProcessor.voronoi.vao = 0;
    }
    if (dataProcessor.voronoi.pts) {
        glDeleteBuffers(1, &dataProcessor.voronoi.pts);
        dataProcessor.voronoi.pts = 0;
    }
    if (dataProcessor.voronoi.pts_back) {
        glDeleteBuffers(1, &dataProcessor.voronoi.pts_back);
        dataProcessor.voronoi.pts_back = 0;
    }
    if (dataProcessor.voronoi.prog) {
        glDeleteProgram(dataProcessor.voronoi.prog);
        dataProcessor.voronoi.prog = 0;
    }
    if (dataProcessor.voronoi.tex) {
        glDeleteTextures(1, &dataProcessor.voronoi.tex);
        dataProcessor.voronoi.tex = 0;
    }
    if (dataProcessor.voronoi.depth) {
        glDeleteTextures(1, &dataProcessor.voronoi.depth);
        dataProcessor.voronoi.depth = 0;
    }
    
    // Clean up Sum resources
    if (dataProcessor.sum.vao) {
        GLint vboId = 0;
        glBindVertexArray(dataProcessor.sum.vao);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &vboId);
        glBindVertexArray(0);
        if (vboId > 0) {
            GLuint uVboId = static_cast<GLuint>(vboId);
            glDeleteBuffers(1, &uVboId);
        }
        glDeleteVertexArrays(1, &dataProcessor.sum.vao);
        dataProcessor.sum.vao = 0;
    }
    if (dataProcessor.sum.tex) {
        glDeleteTextures(1, &dataProcessor.sum.tex);
        dataProcessor.sum.tex = 0;
    }
    if (dataProcessor.sum.fbo) {
        glDeleteFramebuffers(1, &dataProcessor.sum.fbo);
        dataProcessor.sum.fbo = 0;
    }
    if (dataProcessor.sum.prog) {
        glDeleteProgram(dataProcessor.sum.prog);
        dataProcessor.sum.prog = 0;
    }
    
    // Clean up Feedback resources
    if (dataProcessor.feedback.vao) {
        GLint vboId = 0;
        glBindVertexArray(dataProcessor.feedback.vao);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &vboId);
        glBindVertexArray(0);
        if (vboId > 0) {
            GLuint uVboId = static_cast<GLuint>(vboId);
            glDeleteBuffers(1, &uVboId);
        }
        glDeleteVertexArrays(1, &dataProcessor.feedback.vao);
        dataProcessor.feedback.vao = 0;
    }
    if (dataProcessor.feedback.prog) {
        glDeleteProgram(dataProcessor.feedback.prog);
        dataProcessor.feedback.prog = 0;
    }
    
    // Clean up Stipples resources
    if (dataProcessor.stipples.vao) {
        GLint vboId = 0;
        glBindVertexArray(dataProcessor.stipples.vao);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &vboId);
        glBindVertexArray(0);
        if (vboId > 0) {
            GLuint uVboId = static_cast<GLuint>(vboId);
            glDeleteBuffers(1, &uVboId);
        }
        glDeleteVertexArrays(1, &dataProcessor.stipples.vao);
        dataProcessor.stipples.vao = 0;
    }
    if (dataProcessor.stipples.prog) {
        glDeleteProgram(dataProcessor.stipples.prog);
        dataProcessor.stipples.prog = 0;
    }
    
    // Clean up renderscreenStipples and renderscreenQuad
    if (dataProcessor.renderscreenStipples.framebuffer) {
        glDeleteFramebuffers(1, &dataProcessor.renderscreenStipples.framebuffer);
        dataProcessor.renderscreenStipples.framebuffer = 0;
    }
    if (dataProcessor.renderscreenStipples.textureColorbuffer) {
        glDeleteTextures(1, &dataProcessor.renderscreenStipples.textureColorbuffer);
        dataProcessor.renderscreenStipples.textureColorbuffer = 0;
    }
    if (dataProcessor.renderscreenStipples.rbo) {
        glDeleteRenderbuffers(1, &dataProcessor.renderscreenStipples.rbo);
        dataProcessor.renderscreenStipples.rbo = 0;
    }
    
    if (dataProcessor.renderscreenQuad.framebuffer) {
        glDeleteFramebuffers(1, &dataProcessor.renderscreenQuad.framebuffer);
        dataProcessor.renderscreenQuad.framebuffer = 0;
    }
    if (dataProcessor.renderscreenQuad.textureColorbuffer) {
        glDeleteTextures(1, &dataProcessor.renderscreenQuad.textureColorbuffer);
        dataProcessor.renderscreenQuad.textureColorbuffer = 0;
    }
    if (dataProcessor.renderscreenQuad.rbo) {
        glDeleteRenderbuffers(1, &dataProcessor.renderscreenQuad.rbo);
        dataProcessor.renderscreenQuad.rbo = 0;
    }
    
    if (quad_vao) {
        GLint vboId = 0;
        glBindVertexArray(quad_vao);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &vboId);
        glBindVertexArray(0);
        if (vboId > 0) {
            GLuint uVboId = static_cast<GLuint>(vboId);
            glDeleteBuffers(1, &uVboId);
        }
        glDeleteVertexArrays(1, &quad_vao);
        quad_vao = 0;
    }
    if (blit_program) {
        glDeleteProgram(blit_program);
        blit_program = 0;
    }
    cleanup_distributed();
}


void  Solver::check_shader(GLuint shader)
{
    GLint status;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE)
    {
        GLint log_length;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);

        GLchar* info_log = (GLchar*)malloc((log_length + 1) * sizeof(GLchar));
        glGetShaderInfoLog(shader, log_length, NULL, info_log);
        fprintf(stderr, "Error: shader failed with error '%s'\n", info_log);
        exit(-1);
    }
}

GLuint  Solver::shader_compile(GLenum type, const GLchar* src)
{
    assert(type == GL_VERTEX_SHADER || type == GL_FRAGMENT_SHADER);

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);

    check_shader(shader);
    return shader;
}

void  Solver::program_check(GLuint program)
{
    GLint status;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status == GL_FALSE)
    {
        GLint log_length;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);

        GLchar* info_log = (GLchar*)malloc((log_length + 1) * sizeof(GLchar));
        glGetProgramInfoLog(program, log_length, NULL, info_log);
        fprintf(stderr, "Error: linking failed with error '%s'\n", info_log);
        exit(-1);
    }
}

GLuint  Solver::program_link(GLuint vert, GLuint frag)
{
    GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    program_check(program);
    return program;
}


void Solver::fbo_check(const char* description)
{   /*  Check to see if the framebuffer is complete  */
    int status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        fprintf(stderr, "Error: %s framebuffer is incomplete (%i)\n",
                description, status);
        exit(-1);
    }
}

void Solver::teardown(GLint* viewport)
{
    glBindVertexArray(0);
    glUseProgram(0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (viewport)
    {
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    }
}

/*
 *  Builds a quad covering the viewport, returning the relevant VAO
 */
GLuint Solver::quad_new()
{
    GLfloat verts[] = {-1.0f, -1.0f,     1.0f, -1.0f,
                        1.0f,  1.0f,    -1.0f,  1.0f};
    GLuint vbo;
    GLuint vao;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
    glBindVertexArray(0);

    CHECKGLERROR();

    return vao;
}

void Solver::set_aspect_ratio()
{
    if (width > height)
    {
        sx = 1.0f;
        sy = (float)width / (float)height;
    }
    else
    {
        sx = (float)height / (float)width;
        sy = 1.0f;
    }
}



void Solver::voronoi_cone_bind(uint16_t n)
{
    GLuint vbo;
    size_t bytes = (n + 2) * 3 * sizeof(float);
    float* buf = (float*)malloc(bytes);

    /* This is the tip of the cone */
    buf[0] = 0.0f;
    buf[1] = 0.0f;
    buf[2] = -1.0f;

    for (uint16_t i=0; i <= n; ++i)
    {
        float angle = 2.0f * M_PI * i / n;
        buf[i*3 + 3] = cos(angle);
        buf[i*3 + 4] = sin(angle);
        buf[i*3 + 5] = 1.0f;
    }

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, bytes, buf, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

    CHECKGLERROR();

    free(buf);
}

/*
 *  Builds and returns the VBO for cone instances, binding it to vertex
 *  attribute slot 1
 */
GLuint Solver::voronoi_instances(GraphModule& graphModule, int samples)
{
    GLuint vbo;
    size_t bytes = samples * 3 * sizeof(float);
    float* buf = (float*)malloc(bytes);

    /*  Fill the buffer with values between 0 and 1, using        *
     *  rejection sampling to create a good initial distribution  */
    uint16_t i=0;

    float wf=static_cast<float>(width);
    float hf=static_cast<float>(height);

    int attempts = 0;
    const int max_attempts = samples * 100;
    while (i < samples && attempts < max_attempts)
    {
        attempts++;
        int x = rand() % width;
        int y = rand() % height;

       // int x = i*(int)(width/2.0f)+(int)(width/4.0f);
       // int y = (int)(height/4.0f);
       uint16_t p = static_cast<uint8_t>(graphModule.img[y*width + x]);
    //  uint16_t p = graphModule.img[(3*y)*width + 3*x];

        if ( p>0)
        {
            buf[3*i]     = (x + 0.5f) /wf;
            buf[3*i + 1] = (y + 0.5f) /hf;
            buf[3*i + 2] = 0.0f;
            i++;
        }
    }

    if (i < samples)
    {
        samples = i;
    }

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, bytes, buf, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3*sizeof(float), 0);
    glVertexAttribDivisor(1, 1);

    free(buf);
    CHECKGLERROR();

    return vbo;
}

void Solver::voronoi_new(GraphModule& graphModule)
{

    width=graphModule.textures.source_texture.width;
    height=graphModule.textures.source_texture.height;

    set_aspect_ratio();

    glGenVertexArrays(1, &dataProcessor.voronoi.vao);

    glBindVertexArray(dataProcessor.voronoi.vao);
        voronoi_cone_bind(resolution);         /* Uses bound VAO   */
        dataProcessor.voronoi.pts = voronoi_instances(graphModule, samples);            /* (same) */
    glBindVertexArray(0);

    glGenBuffers(1, &dataProcessor.voronoi.pts_back);
    glBindBuffer(GL_ARRAY_BUFFER, dataProcessor.voronoi.pts_back);
    glBufferData(GL_ARRAY_BUFFER, samples * 3 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    char *src_buffer = new char[MAX_SHADER_BUFFERSIZE]();
    dataProcessor.voronoi.prog = shaderutils.CreateRenderProgram((path_string+"shaders/"+ "noise/vs_voronoi.glsl").data(),
                                     (path_string+"shaders/"+ "noise/fs_voronoi.glsl").data(),
                                     src_buffer);

    delete [] src_buffer;

    dataProcessor.voronoi.tex   = graphModule.texture_new();
    dataProcessor.voronoi.depth = graphModule.texture_new();
    dataProcessor.voronoi.img   = graphModule.textures.source_texture.id;

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glBindTexture(GL_TEXTURE_2D, dataProcessor.voronoi.tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height,
                 0, GL_RGB, GL_UNSIGNED_BYTE, 0);

    glBindTexture(GL_TEXTURE_2D, dataProcessor.voronoi.depth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, width, height,
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, 0);

    glBindTexture(GL_TEXTURE_2D, dataProcessor.voronoi.img);

    glGenFramebuffers(1, &dataProcessor.voronoi.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.voronoi.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, dataProcessor.voronoi.tex, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D, dataProcessor.voronoi.depth, 0);
    fbo_check("voronoi");

    CHECKGLERROR();

    teardown(NULL);
}

void Solver::voronoi_draw(GraphModule& graphModule)
{
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.voronoi.fbo);

    GLint viewport[4];
    //save view port
    glGetIntegerv(GL_VIEWPORT, viewport);
    glViewport(0, 0, width, height);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);


    float scaleCone=1.0f;
    glUseProgram(dataProcessor.voronoi.prog);
    glBindVertexArray(dataProcessor.voronoi.vao);
    glUniform2f(glGetUniformLocation(dataProcessor.voronoi.prog, "scale"), scaleCone*sx, scaleCone*sy);
    glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, resolution+2, samples);

    //restore viewport
    teardown(viewport);
    CHECKGLERROR();
}


void Solver::sum_new(GraphModule& graphModule)
{
    dataProcessor.sum.vao = quad_new();
    dataProcessor.sum.tex = graphModule.texture_newLiner();
    glBindTexture(GL_TEXTURE_2D, dataProcessor.sum.tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, samples, height, 0, GL_RGBA, GL_FLOAT, 0);

    glGenFramebuffers(1, &dataProcessor.sum.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.sum.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, dataProcessor.sum.tex, 0);
    fbo_check("sum");

    char *src_buffer = new char[MAX_SHADER_BUFFERSIZE]();
    dataProcessor.sum.prog = shaderutils.CreateRenderProgram((path_string+"shaders/"+ "noise/vs_quad.glsl").data(),
                                     (path_string+"shaders/"+ "noise/fs_sum.glsl").data(),
                                     src_buffer);
    delete [] src_buffer;
    teardown(NULL);
    CHECKGLERROR();
}

void Solver::sum_draw(GraphModule& graphModule)
{
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.sum.fbo);

    // Save viewport size and restore it later
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glViewport(0, 0, samples, height);
    glDisable(GL_BLEND);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(dataProcessor.sum.prog);
    glBindVertexArray(dataProcessor.sum.vao);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, dataProcessor.voronoi.tex);
    glUniform1i(glGetUniformLocation(dataProcessor.sum.prog, "voronoi"), 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, graphModule.textures.source_texture.id);
    glUniform1i(glGetUniformLocation(dataProcessor.sum.prog, "img"), 1);

    glUniform1i(glGetUniformLocation(dataProcessor.sum.prog, "dark_background"), graphModule.dark_background ? 1 : 0);

    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    CHECKGLERROR();
    teardown(viewport);
}


GLuint Solver::feedback_indices(uint16_t samples, GLuint pts_vbo)
{
    GLuint vao;
    GLuint vbo;
    size_t bytes = sizeof(GLuint) * samples;
    GLuint* indices = (GLuint*)malloc(bytes);

    for (uint16_t i=0; i < samples; ++i)
    {
        indices[i] = (GLuint)(i);
    }

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, bytes, indices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribIPointer(0, 1, GL_UNSIGNED_INT, 0, nullptr);

        // Bind the old positions VBO to location 1
        glBindBuffer(GL_ARRAY_BUFFER, pts_vbo);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glBindVertexArray(0);
    CHECKGLERROR();

    free(indices);
    return vao;
}


void Solver::feedback_new(GraphModule& graphModule)
{

    dataProcessor.feedback.prog = glCreateProgram();
    //GLuint shader = shader_compile(GL_VERTEX_SHADER, feedback_src);

    char *src_buffer = new char[MAX_SHADER_BUFFERSIZE]();
    GLuint shader = shaderutils.CreateVertexShader((path_string+"shaders/"+ "noise/vs_feedback.glsl").data(), src_buffer);
    delete [] src_buffer;

    glAttachShader(dataProcessor.feedback.prog, shader);
    glDeleteShader(shader);
    const GLchar* varying[] = {"pos"};
    glTransformFeedbackVaryings(dataProcessor.feedback.prog, 1, varying, GL_INTERLEAVED_ATTRIBS);
    glLinkProgram(dataProcessor.feedback.prog);
    program_check(dataProcessor.feedback.prog);

    dataProcessor.feedback.vao = feedback_indices(samples, dataProcessor.voronoi.pts);

    CHECKGLERROR();
}


void Solver::check_stipple_angles(size_t size) {
    if (stipple_angles.size() != size) {
        size_t old_size = stipple_angles.size();
        stipple_angles.resize(size);
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dis(0.0f, 2.0f * M_PI);
        for (size_t i = old_size; i < size; ++i) {
            stipple_angles[i] = dis(gen);
        }
    }
}

void Solver::feedback_draw(GraphModule& graphModule)
{
    glEnable(GL_RASTERIZER_DISCARD);
    glBindVertexArray(dataProcessor.feedback.vao);
    glUseProgram(dataProcessor.feedback.prog);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, dataProcessor.sum.tex);
    glUniform1i(glGetUniformLocation(dataProcessor.feedback.prog, "summed"), 0);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, dataProcessor.voronoi.pts_back);

    glBeginTransformFeedback(GL_POINTS);
    glDrawArrays(GL_POINTS, 0, samples);
    glEndTransformFeedback();

    glDisable(GL_RASTERIZER_DISCARD);

    // Copy new positions back to primary buffer
    bool run_repulsion = (graphModule.show_distributed_noise && graphModule.distributed_local_repulsion) ||
                         (!graphModule.show_distributed_noise && graphModule.gpu_local_repulsion);
    bool run_active = graphModule.stipple_active_propulsion;

    if (graphModule.show_distributed_noise || run_repulsion || run_active) {
        // Read old points (from pts)
        std::vector<glm::vec3> old_pts(samples);
        glBindBuffer(GL_ARRAY_BUFFER, dataProcessor.voronoi.pts);
        glGetBufferSubData(GL_ARRAY_BUFFER, 0, samples * sizeof(glm::vec3), old_pts.data());

        // Read new points (from pts_back)
        std::vector<glm::vec3> new_pts(samples);
        glBindBuffer(GL_ARRAY_BUFFER, dataProcessor.voronoi.pts_back);
        glGetBufferSubData(GL_ARRAY_BUFFER, 0, samples * sizeof(glm::vec3), new_pts.data());

        // 1. Process boundary constraints for Distributed Noise
        for (int i = 0; i < samples; ++i) {
            if (graphModule.show_distributed_noise) {
                if (old_pts[i].z >= 1.5f) {
                    // Keep boundary points fixed!
                    new_pts[i] = old_pts[i];
                } else {
                    // Update with relaxed position from GPU, preserving original z rank!
                    float original_z = old_pts[i].z;
                    new_pts[i].z = original_z;
                }
            } else {
                new_pts[i].z = old_pts[i].z;
            }
        }

        // 2. Apply Active Self-Propelled Stipples if enabled
        if (graphModule.stipple_active_propulsion && !new_pts.empty()) {
            check_stipple_angles(samples);

            float dt = 0.05f;
            float Dr = graphModule.stipple_rotational_diffusion;
            float v0 = graphModule.stipple_propulsion_v0;

            std::random_device rd;
            std::mt19937 gen(rd());
            std::normal_distribution<float> norm_dis(0.0f, 1.0f);

            for (int i = 0; i < samples; ++i) {
                if (graphModule.show_distributed_noise && new_pts[i].z >= 1.5f) continue; // do not move fixed boundary points

                // Rotate polarization angle randomly (Brownian / rotational diffusion)
                float noise = norm_dis(gen) * std::sqrt(2.0f * Dr * dt);
                stipple_angles[i] += noise;

                // Move stipple along polarization director
                new_pts[i].x += cos(stipple_angles[i]) * v0;
                new_pts[i].y += sin(stipple_angles[i]) * v0;
                new_pts[i].x = std::clamp(new_pts[i].x, 0.0f, 1.0f);
                new_pts[i].y = std::clamp(new_pts[i].y, 0.0f, 1.0f);
            }
        }

        // 3. Apply Local Repulsion if enabled
        if (run_repulsion) {
            float r_rep = graphModule.show_distributed_noise ? graphModule.distributed_repulsion_radius : graphModule.gpu_repulsion_radius;
            float force_mag = graphModule.show_distributed_noise ? graphModule.distributed_repulsion_force : graphModule.gpu_repulsion_force;
            int iterations = graphModule.show_distributed_noise ? graphModule.distributed_repulsion_iterations : graphModule.gpu_repulsion_iterations;

            int img_w = graphModule.textures.source_texture.width;
            int img_h = graphModule.textures.source_texture.height;
            const unsigned char* img_data = (const unsigned char*)graphModule.img;

            for (int iter = 0; iter < iterations; ++iter) {
                std::vector<glm::vec3> relaxed_pts = new_pts;
                float max_r = r_rep * 1.5f; // maximum local radius
                float cell = max_r;
                int gw = std::max(1, (int)(1.0f / cell));
                int gh = std::max(1, (int)(1.0f / cell));
                std::vector<std::vector<std::vector<int>>> grid(gw, std::vector<std::vector<int>>(gh));
                for (int i = 0; i < samples; ++i) {
                    int gx = std::clamp((int)(new_pts[i].x / cell), 0, gw - 1);
                    int gy = std::clamp((int)(new_pts[i].y / cell), 0, gh - 1);
                    grid[gx][gy].push_back(i);
                }
                
                for (int i = 0; i < samples; ++i) {
                    if (graphModule.show_distributed_noise && new_pts[i].z >= 1.5f) continue; // do not move fixed boundary points
                    
                    glm::vec3 pi = new_pts[i];
                    
                    // Compute adaptive repulsion radius based on local image density (cell area proxy)
                    float r_local = r_rep;
                    if (graphModule.repulsion_area_constrained && img_data && img_w > 0 && img_h > 0) {
                        int img_x = std::clamp((int)(pi.x * (img_w - 1)), 0, img_w - 1);
                        int img_y = std::clamp((int)((1.0f - pi.y) * (img_h - 1)), 0, img_h - 1);
                        float intensity = img_data[img_y * img_w + img_x] / 255.0f;
                        float local_density = graphModule.dark_background ? intensity : (1.0f - intensity);
                        r_local = r_rep * (1.5f - 1.0f * local_density);
                    }
                    
                    int gx = std::clamp((int)(pi.x / cell), 0, gw - 1);
                    int gy = std::clamp((int)(pi.y / cell), 0, gh - 1);
                    
                    glm::vec3 force(0.0f);
                    for (int dx = -1; dx <= 1; ++dx) {
                        for (int dy = -1; dy <= 1; ++dy) {
                            int nx = gx + dx;
                            int ny = gy + dy;
                            if (nx >= 0 && nx < gw && ny >= 0 && ny < gh) {
                                for (int idx : grid[nx][ny]) {
                                    if (idx == i) continue;
                                    glm::vec3 pj = new_pts[idx];
                                    float d = glm::distance(glm::vec2(pi.x, pi.y), glm::vec2(pj.x, pj.y));
                                    if (d < r_local && d > 1e-6f) {
                                        float push = (1.0f - d / r_local) * force_mag;
                                        force += glm::normalize(glm::vec3(pi.x - pj.x, pi.y - pj.y, 0.0f)) * push;
                                    }
                                }
                            }
                        }
                    }
                    relaxed_pts[i].x = std::clamp(pi.x + force.x * 0.05f, 0.0f, 1.0f);
                    relaxed_pts[i].y = std::clamp(pi.y + force.y * 0.05f, 0.0f, 1.0f);
                }
                new_pts = relaxed_pts;
            }
        }

        // Upload final positions back to pts VBO
        glBindBuffer(GL_ARRAY_BUFFER, dataProcessor.voronoi.pts);
        glBufferSubData(GL_ARRAY_BUFFER, 0, samples * sizeof(glm::vec3), new_pts.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    } else {
        glBindBuffer(GL_COPY_READ_BUFFER, dataProcessor.voronoi.pts_back);
        glBindBuffer(GL_COPY_WRITE_BUFFER, dataProcessor.voronoi.pts);
        glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, 0, 0, samples * 3 * sizeof(float));
        glBindBuffer(GL_COPY_READ_BUFFER, 0);
        glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
    }

    teardown(NULL);
    CHECKGLERROR();
    CHECKGLERROR();
}



void Solver::stipples_new(GraphModule& graphModule)
{

    glGenVertexArrays(1, &dataProcessor.stipples.vao);
    glBindVertexArray(dataProcessor.stipples.vao);

    int circleResolution=resolution;
    {   // Make and bind a VBO that draws a simple circle
        GLuint vbo;
        size_t bytes = (2 + circleResolution) * 2 * sizeof(float);
        float* buf = (float*)malloc(bytes);

        buf[0] = 0;
        buf[1] = 0;
        for (size_t i=0; i <=circleResolution; ++i)
        {
            float angle = 2 * M_PI * i / circleResolution;
            buf[i*2 + 0] = cos(angle);
            buf[i*2 + 1] = sin(angle);
        }

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, bytes, buf, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);

        free(buf);
    }

    // Bind the Voronoi points array to location 1 in the VAO
    glBindBuffer(GL_ARRAY_BUFFER, dataProcessor.voronoi.pts);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3*sizeof(float), 0);
    glVertexAttribDivisor(1, 1);

    char *src_buffer = new char[MAX_SHADER_BUFFERSIZE]();
    dataProcessor.stipples.prog = shaderutils.CreateRenderProgram((path_string+"shaders/"+ "noise/vs_stipples.glsl").data(),
                                     (path_string+"shaders/"+ "noise/fs_stipples.glsl").data(),
                                     src_buffer);
    delete [] src_buffer;

    CHECKGLERROR();


    teardown(NULL);

}


void Solver::stipples_draw(GraphModule& graphModule)
{

    // bind to framebuffer and draw scene as we normally would to color texture
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.renderscreenStipples.framebuffer);
    glEnable(GL_DEPTH_TEST);
    // make sure we clear the framebuffer's content
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glViewport(0, 0, width, height);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


    glUseProgram(dataProcessor.stipples.prog);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, graphModule.textures.source_color_texture.id);
    glUniform1i(glGetUniformLocation(dataProcessor.stipples.prog, "color_img"), 0);

    glUniform1i(glGetUniformLocation(dataProcessor.stipples.prog, "use_color"), graphModule.use_color ? 1 : 0);

    glUniform1i(glGetUniformLocation(dataProcessor.stipples.prog, "palette_size"), graphModule.palette_colors);
    if (graphModule.palette_colors > 0 && !graphModule.color_palette.empty()) {
        glUniform3fv(glGetUniformLocation(dataProcessor.stipples.prog, "palette[0]"),
                     graphModule.color_palette.size(),
                     &graphModule.color_palette[0].x);
    }

    if (graphModule.stipple_two_passes) {
        // Read points
        std::vector<glm::vec3> pts(samples);
        glBindBuffer(GL_ARRAY_BUFFER, dataProcessor.voronoi.pts);
        glGetBufferSubData(GL_ARRAY_BUFFER, 0, samples * sizeof(glm::vec3), pts.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // Partition
        std::vector<glm::vec3> pts_large;
        std::vector<glm::vec3> pts_small;
        for (const auto& p : pts) {
            if (p.z > graphModule.stipple_split_threshold) {
                pts_large.push_back(p);
            } else {
                pts_small.push_back(p);
            }
        }

        // Initialize two pass buffers if needed
        if (!stipples_two_pass_vbo) {
            glGenBuffers(1, &stipples_two_pass_vbo);
        }
        if (!stipples_two_pass_vao) {
            glGenVertexArrays(1, &stipples_two_pass_vao);
            glBindVertexArray(stipples_two_pass_vao);

            int circleResolution = resolution;
            size_t bytes = (2 + circleResolution) * 2 * sizeof(float);
            float* buf = (float*)malloc(bytes);
            buf[0] = 0.0f;
            buf[1] = 0.0f;
            for (int i = 0; i <= circleResolution; ++i) {
                float angle = 2.0f * M_PI * i / circleResolution;
                buf[i * 2 + 0] = cos(angle);
                buf[i * 2 + 1] = sin(angle);
            }

            GLuint vbo;
            glGenBuffers(1, &vbo);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glBufferData(GL_ARRAY_BUFFER, bytes, buf, GL_STATIC_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
            free(buf);

            glBindBuffer(GL_ARRAY_BUFFER, stipples_two_pass_vbo);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), 0);
            glVertexAttribDivisor(1, 1);
            glBindVertexArray(0);
        }

        // Pass 1: Large points
        if (!pts_large.empty()) {
            glBindBuffer(GL_ARRAY_BUFFER, stipples_two_pass_vbo);
            glBufferData(GL_ARRAY_BUFFER, pts_large.size() * sizeof(glm::vec3), pts_large.data(), GL_DYNAMIC_DRAW);
            glBindBuffer(GL_ARRAY_BUFFER, 0);

            glUniform2f(glGetUniformLocation(dataProcessor.stipples.prog, "radius"),
                        graphModule.stipple_radius * sx * graphModule.stipple_scale_large,
                        graphModule.stipple_radius * sy * graphModule.stipple_scale_large);

            glBindVertexArray(stipples_two_pass_vao);
            glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, resolution + 2, pts_large.size());
        }

        // Pass 2: Small points on top
        if (!pts_small.empty()) {
            glBindBuffer(GL_ARRAY_BUFFER, stipples_two_pass_vbo);
            glBufferData(GL_ARRAY_BUFFER, pts_small.size() * sizeof(glm::vec3), pts_small.data(), GL_DYNAMIC_DRAW);
            glBindBuffer(GL_ARRAY_BUFFER, 0);

            glUniform2f(glGetUniformLocation(dataProcessor.stipples.prog, "radius"),
                        graphModule.stipple_radius * sx * graphModule.stipple_scale_small,
                        graphModule.stipple_radius * sy * graphModule.stipple_scale_small);

            glBindVertexArray(stipples_two_pass_vao);
            glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, resolution + 2, pts_small.size());
        }

    } else {
        // Single pass standard draw
        glUniform2f(glGetUniformLocation(dataProcessor.stipples.prog, "radius"),
                    graphModule.stipple_radius * sx, graphModule.stipple_radius * sy);

        glBindVertexArray(dataProcessor.stipples.vao);
        glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, resolution + 2, samples);
    }

    CHECKGLERROR();

    // now bind back to default framebuffer and draw a quad plane with the attached framebuffer color texture
     glBindFramebuffer(GL_FRAMEBUFFER, 0);
     glDisable(GL_DEPTH_TEST); // disable depth test so screen-space quad isn't discarded due to depth test.


     teardown(viewport);

     CHECKGLERROR();
}



void Solver::add_setup(GraphModule& graphModule)
{
    quad_vao = quad_new();

    char *src_buffer = new char[MAX_SHADER_BUFFERSIZE]();
    blit_program = shaderutils.CreateRenderProgram((path_string+"shaders/"+ "noise/vs_quad.glsl").data(),
                                     (path_string+"shaders/"+ "noise/fs_blit.glsl").data(),
                                     src_buffer);
    delete [] src_buffer;

    CHECKGLERROR();

    // framebuffer configuration Stipples

    glGenFramebuffers(1, &dataProcessor.renderscreenStipples.framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.renderscreenStipples.framebuffer);
    // create a color attachment texture

    glGenTextures(1, &dataProcessor.renderscreenStipples.textureColorbuffer);
    glBindTexture(GL_TEXTURE_2D, dataProcessor.renderscreenStipples.textureColorbuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, dataProcessor.renderscreenStipples.textureColorbuffer, 0);
    // create a renderbuffer object for depth and stencil attachment (we won't be sampling these)
    glGenRenderbuffers(1, &dataProcessor.renderscreenStipples.rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, dataProcessor.renderscreenStipples.rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height); // use a single renderbuffer object for both a depth AND stencil buffer.
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, dataProcessor.renderscreenStipples.rbo); // now actually attach it
    // now that we actually created the framebuffer and added all attachments we want to check if it is actually complete now
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

     CHECKGLERROR();

    // framebuffer configuration Stipples

    glGenFramebuffers(1, &dataProcessor.renderscreenQuad.framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.renderscreenQuad.framebuffer);
    // create a color attachment texture

    glGenTextures(1, &dataProcessor.renderscreenQuad.textureColorbuffer);
    glBindTexture(GL_TEXTURE_2D, dataProcessor.renderscreenQuad.textureColorbuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, dataProcessor.renderscreenQuad.textureColorbuffer, 0);
    // create a renderbuffer object for depth and stencil attachment (we won't be sampling these)

    glGenRenderbuffers(1, &dataProcessor.renderscreenQuad.rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, dataProcessor.renderscreenQuad.rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height); // use a single renderbuffer object for both a depth AND stencil buffer.
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, dataProcessor.renderscreenQuad.rbo); // now actually attach it
    // now that we actually created the framebuffer and added all attachments we want to check if it is actually complete now
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

     CHECKGLERROR();


}



void Solver::draw_quad(GraphModule& graphModule)
{

     // bind to framebuffer and draw scene as we normally would to color texture
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.renderscreenQuad.framebuffer);
   // glEnable(GL_DEPTH_TEST);
    // make sure we clear the framebuffer's content

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glViewport(0, 0, width, height);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // we're not using the stencil buffer now
    glUseProgram(dataProcessor.stipples.prog);

    glUniform2f(glGetUniformLocation(dataProcessor.stipples.prog, "radius"),
                radius * sx, radius * sy);
    glBindVertexArray(dataProcessor.stipples.vao);
    glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, resolution+2, samples);


    /*  Then draw the quad   */
    glBindVertexArray(quad_vao);
    glUseProgram(blit_program);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, dataProcessor.voronoi.tex);
    glUniform1i(glGetUniformLocation(blit_program, "tex"), 0);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);




    CHECKGLERROR();

    // now bind back to default framebuffer and draw a quad plane with the attached framebuffer color texture
     glBindFramebuffer(GL_FRAMEBUFFER, 0);
     glDisable(GL_DEPTH_TEST); // disable depth test so screen-space quad isn't discarded due to depth test.
     // clear all relevant buffers
   //  glClearColor(1.0f, 1.0f, 1.0f, 1.0f); // set clear color to white (not really necessary actually, since we won't be able to see behind the quad anyways)
   //  glClear(GL_COLOR_BUFFER_BIT);

    teardown(viewport);

    CHECKGLERROR();

}

void Solver::cleanup_distributed() {
    if (dist_points_vao) {
        glDeleteVertexArrays(1, &dist_points_vao);
        dist_points_vao = 0;
    }
    if (dist_points_vbo) {
        glDeleteBuffers(1, &dist_points_vbo);
        dist_points_vbo = 0;
    }
    if (dist_grid_vao) {
        glDeleteVertexArrays(1, &dist_grid_vao);
        dist_grid_vao = 0;
    }
    if (dist_grid_vbo) {
        glDeleteBuffers(1, &dist_grid_vbo);
        dist_grid_vbo = 0;
    }
    if (dist_seams_vao) {
        glDeleteVertexArrays(1, &dist_seams_vao);
        dist_seams_vao = 0;
    }
    if (dist_seams_vbo) {
        glDeleteBuffers(1, &dist_seams_vbo);
        dist_seams_vbo = 0;
    }
    if (stipples_two_pass_vao) {
        glDeleteVertexArrays(1, &stipples_two_pass_vao);
        stipples_two_pass_vao = 0;
    }
    if (stipples_two_pass_vbo) {
        glDeleteBuffers(1, &stipples_two_pass_vbo);
        stipples_two_pass_vbo = 0;
    }
    current_grid_size = 0;
    current_tiling_mode = -1;
    current_show_single_tile = false;
    current_show_seams = false;
}

void Solver::precompute_distributed_noise(float r_base, float r_edge) {
    cleanup_distributed();
    
    // Sample a single tile for the unmerged reference
    base_tile_unmerged = DistributedNoise::poisson_disk_sample(r_base);
    
    // Precompute the Wang tiles
    wang_tiles = DistributedNoise::precompute_wang_tiles(r_base, r_edge);
}

void Solver::update_distributed_noise(GraphModule& graphModule, int grid_size, int tiling_mode, bool show_single_tile, bool show_seams) {
    if (wang_tiles.empty()) return;

    if (grid_size == current_grid_size && 
        tiling_mode == current_tiling_mode && 
        show_single_tile == current_show_single_tile && 
        show_seams == current_show_seams &&
        graphModule.distributed_density_scale == current_density_scale &&
        graphModule.distributed_local_repulsion == current_local_repulsion &&
        graphModule.distributed_repulsion_radius == current_repulsion_radius &&
        graphModule.distributed_repulsion_force == current_repulsion_force &&
        graphModule.distributed_repulsion_iterations == current_repulsion_iterations &&
        graphModule.distributed_trace_seams_with_points == current_trace_seams_with_points &&
        graphModule.distributed_seam_point_size == current_seam_point_size &&
        graphModule.distributed_seam_point_spacing == current_seam_point_spacing &&
        graphModule.textures.source_texture.id == current_texture_id &&
        graphModule.dark_background == current_dark_background &&
        dist_points_vao != 0) {
        return; // nothing changed
    }

    current_grid_size = grid_size;
    current_tiling_mode = tiling_mode;
    current_show_single_tile = show_single_tile;
    current_show_seams = show_seams;
    current_density_scale = graphModule.distributed_density_scale;
    current_local_repulsion = graphModule.distributed_local_repulsion;
    current_repulsion_radius = graphModule.distributed_repulsion_radius;
    current_repulsion_force = graphModule.distributed_repulsion_force;
    current_repulsion_iterations = graphModule.distributed_repulsion_iterations;
    current_trace_seams_with_points = graphModule.distributed_trace_seams_with_points;
    current_seam_point_size = graphModule.distributed_seam_point_size;
    current_seam_point_spacing = graphModule.distributed_seam_point_spacing;
    current_texture_id = graphModule.textures.source_texture.id;
    current_dark_background = graphModule.dark_background;

    int w = show_single_tile ? 1 : grid_size;
    int h = show_single_tile ? 1 : grid_size;
    bool merged = (tiling_mode == 1);

    // 1. Grid Points Generation
    distributed_points = DistributedNoise::tile_grid(
        wang_tiles, w, h, merged, grid_seams, base_tile_unmerged,
        (const unsigned char*)graphModule.img,
        graphModule.textures.source_texture.width,
        graphModule.textures.source_texture.height,
        graphModule.dark_background,
        graphModule.distributed_density_scale
    );
    dist_points_count = distributed_points.size();

    std::vector<glm::vec3> normalized_pts;
    for (const auto& p : distributed_points) {
        float gpu_z = (p.z >= 1.5f) ? 2.0f : 1.0f;
        normalized_pts.push_back(glm::vec3(p.x / w, p.y / h, gpu_z));
    }

    // 2. CPU Local Repulsion
    if (graphModule.distributed_local_repulsion && !normalized_pts.empty()) {
        float r_rep = graphModule.distributed_repulsion_radius;
        float force_mag = graphModule.distributed_repulsion_force;
        for (int iter = 0; iter < graphModule.distributed_repulsion_iterations; ++iter) {
            std::vector<glm::vec3> next_pts = normalized_pts;
            float cell = r_rep;
            int gw = std::max(1, (int)(1.0f / cell));
            int gh = std::max(1, (int)(1.0f / cell));
            std::vector<std::vector<std::vector<int>>> grid(gw, std::vector<std::vector<int>>(gh));
            for (size_t i = 0; i < normalized_pts.size(); ++i) {
                int gx = std::clamp((int)(normalized_pts[i].x / cell), 0, gw - 1);
                int gy = std::clamp((int)(normalized_pts[i].y / cell), 0, gh - 1);
                grid[gx][gy].push_back(i);
            }
            
            for (size_t i = 0; i < normalized_pts.size(); ++i) {
                glm::vec3 pi = normalized_pts[i];
                int gx = std::clamp((int)(pi.x / cell), 0, gw - 1);
                int gy = std::clamp((int)(pi.y / cell), 0, gh - 1);
                
                glm::vec3 force(0.0f);
                for (int dx = -1; dx <= 1; ++dx) {
                    for (int dy = -1; dy <= 1; ++dy) {
                        int nx = gx + dx;
                        int ny = gy + dy;
                        if (nx >= 0 && nx < gw && ny >= 0 && ny < gh) {
                            for (int idx : grid[nx][ny]) {
                                if (idx == (int)i) continue;
                                glm::vec3 pj = normalized_pts[idx];
                                float d = glm::distance(glm::vec2(pi.x, pi.y), glm::vec2(pj.x, pj.y));
                                if (d < r_rep && d > 1e-6f) {
                                    float push = (1.0f - d / r_rep) * force_mag;
                                    force += glm::normalize(glm::vec3(pi.x - pj.x, pi.y - pj.y, 0.0f)) * push;
                                }
                            }
                        }
                    }
                }
                next_pts[i].x = std::clamp(pi.x + force.x * 0.05f, 0.0f, 1.0f);
                next_pts[i].y = std::clamp(pi.y + force.y * 0.05f, 0.0f, 1.0f);
            }
            normalized_pts = next_pts;
        }
    }

    // Upload to main Voronoi points buffer
    glBindBuffer(GL_ARRAY_BUFFER, dataProcessor.voronoi.pts);
    glBufferData(GL_ARRAY_BUFFER, normalized_pts.size() * sizeof(glm::vec3), normalized_pts.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Resize pts_back buffer to match
    glBindBuffer(GL_ARRAY_BUFFER, dataProcessor.voronoi.pts_back);
    glBufferData(GL_ARRAY_BUFFER, normalized_pts.size() * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Update samples count
    samples = normalized_pts.size();

    if (!dist_points_vbo) glGenBuffers(1, &dist_points_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, dist_points_vbo);
    glBufferData(GL_ARRAY_BUFFER, normalized_pts.size() * sizeof(glm::vec3), normalized_pts.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (!dist_points_vao) {
        glGenVertexArrays(1, &dist_points_vao);
        glBindVertexArray(dist_points_vao);

        // Bind circle geometry to attribute location 0
        int circleResolution = resolution;
        size_t bytes = (2 + circleResolution) * 2 * sizeof(float);
        float* buf = (float*)malloc(bytes);
        buf[0] = 0.0f;
        buf[1] = 0.0f;
        for (int i = 0; i <= circleResolution; ++i) {
            float angle = 2.0f * M_PI * i / circleResolution;
            buf[i * 2 + 0] = cos(angle);
            buf[i * 2 + 1] = sin(angle);
        }

        GLuint circle_vbo;
        glGenBuffers(1, &circle_vbo);
        glBindBuffer(GL_ARRAY_BUFFER, circle_vbo);
        glBufferData(GL_ARRAY_BUFFER, bytes, buf, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
        free(buf);

        // Bind instance positions to attribute location 1
        glBindBuffer(GL_ARRAY_BUFFER, dist_points_vbo);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), 0);
        glVertexAttribDivisor(1, 1);

        glBindVertexArray(0);
    }

    // 2. Grid Lines Generation
    std::vector<glm::vec3> grid_lines;
    for (int x = 0; x <= w; ++x) {
        grid_lines.push_back(glm::vec3((float)x / w, 0.0f, 0.0f));
        grid_lines.push_back(glm::vec3((float)x / w, 1.0f, 0.0f));
    }
    for (int y = 0; y <= h; ++y) {
        grid_lines.push_back(glm::vec3(0.0f, (float)y / h, 0.0f));
        grid_lines.push_back(glm::vec3(1.0f, (float)y / h, 0.0f));
    }
    dist_grid_vertices = grid_lines.size();

    if (!dist_grid_vbo) glGenBuffers(1, &dist_grid_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, dist_grid_vbo);
    glBufferData(GL_ARRAY_BUFFER, grid_lines.size() * sizeof(glm::vec3), grid_lines.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (!dist_grid_vao) {
        glGenVertexArrays(1, &dist_grid_vao);
        glBindVertexArray(dist_grid_vao);
        glBindBuffer(GL_ARRAY_BUFFER, dist_grid_vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), 0);
        glBindVertexArray(0);
    }

    // 3. Seam Lines Generation
    std::vector<glm::vec3> seam_lines;
    if (show_seams) {
        for (const auto& seam : grid_seams) {
            if (seam.vertices.size() >= 2) {
                for (size_t i = 0; i < seam.vertices.size() - 1; ++i) {
                    seam_lines.push_back(glm::vec3(seam.vertices[i].x / w, seam.vertices[i].y / h, 0.0f));
                    seam_lines.push_back(glm::vec3(seam.vertices[i+1].x / w, seam.vertices[i+1].y / h, 0.0f));
                }
            }
        }
    }
    dist_seams_vertices = seam_lines.size();

    if (!dist_seams_vbo) glGenBuffers(1, &dist_seams_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, dist_seams_vbo);
    if (!seam_lines.empty()) {
        glBufferData(GL_ARRAY_BUFFER, seam_lines.size() * sizeof(glm::vec3), seam_lines.data(), GL_STATIC_DRAW);
    } else {
        glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_STATIC_DRAW);
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (!dist_seams_vao) {
        glGenVertexArrays(1, &dist_seams_vao);
        glBindVertexArray(dist_seams_vao);
        glBindBuffer(GL_ARRAY_BUFFER, dist_seams_vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), 0);
        glBindVertexArray(0);
    }
}

void Solver::distributed_draw(GraphModule& graphModule) {
    if (dist_points_count == 0) return;

    // 1. Run the main GPU Voronoi and Stipple rendering pipeline on the tiled points!
    samples = dist_points_count;
    
    // Scale stipple radius down based on grid size to prevent overlap
    int w = current_show_single_tile ? 1 : current_grid_size;
    int h = current_show_single_tile ? 1 : current_grid_size;
    voronoi_draw(graphModule);
    draw_quad(graphModule);
    stipples_draw(graphModule);

    // 2. Draw Grid Lines on top of the stipples framebuffer!
    glBindFramebuffer(GL_FRAMEBUFFER, dataProcessor.renderscreenStipples.framebuffer);
    glEnable(GL_DEPTH_TEST);
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glViewport(0, 0, width, height);

    glUseProgram(graphModule.pgm_.basic);
    // Construct ortho MVP to map [0,1]^2 to viewport space
    glm::mat4 orthoMVP = glm::mat4(1.0f);
    orthoMVP[0][0] = 2.0f;
    orthoMVP[1][1] = 2.0f;
    orthoMVP[3][0] = -1.0f;
    orthoMVP[3][1] = -1.0f;
    glUniformMatrix4fv(glGetUniformLocation(graphModule.pgm_.basic, "uMVP"), 1, GL_FALSE, &orthoMVP[0][0]);
    glUniform1f(glGetUniformLocation(graphModule.pgm_.basic, "uScaleFactor"), 1.0f);

    glLineWidth(2.0f);
    glUniform4f(glGetUniformLocation(graphModule.pgm_.basic, "uColor"), 0.4f, 0.4f, 0.4f, 1.0f);
    glBindVertexArray(dist_grid_vao);
    glDrawArrays(GL_LINES, 0, dist_grid_vertices);

    // 3. Draw Seams
    if (current_show_seams) {
        if (graphModule.distributed_trace_seams_with_points) {
            // Generate seam points by interpolating
            std::vector<glm::vec2> seam_pts;
            float step = graphModule.distributed_seam_point_spacing;
            for (const auto& seam : grid_seams) {
                if (seam.vertices.size() >= 2) {
                    for (size_t i = 0; i < seam.vertices.size() - 1; ++i) {
                        glm::vec2 A(seam.vertices[i].x / w, seam.vertices[i].y / h);
                        glm::vec2 B(seam.vertices[i+1].x / w, seam.vertices[i+1].y / h);
                        float dist = glm::distance(A, B);
                        int num_steps = std::max(1, (int)(dist / step));
                        for (int s = 0; s <= num_steps; ++s) {
                            float t = (float)s / num_steps;
                            seam_pts.push_back(glm::mix(A, B, t));
                        }
                    }
                }
            }

            glUseProgram(graphModule.pgm_.basic);
            glUniform4f(glGetUniformLocation(graphModule.pgm_.basic, "uColor"), 0.9f, 0.1f, 0.1f, 1.0f);
            glUniform1f(glGetUniformLocation(graphModule.pgm_.basic, "uScaleFactor"), graphModule.distributed_seam_point_size);
            GLint mvp_loc = glGetUniformLocation(graphModule.pgm_.basic, "uMVP");

            glBindVertexArray(dataProcessor.stipples.vao);
            glDisableVertexAttribArray(1);

            for (const auto& pt : seam_pts) {
                glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(pt.x, pt.y, 0.0f));
                glm::mat4 mvp = orthoMVP * model;
                glUniformMatrix4fv(mvp_loc, 1, GL_FALSE, &mvp[0][0]);
                glDrawArrays(GL_TRIANGLE_FAN, 0, resolution + 2);
            }

            glEnableVertexAttribArray(1); // restore
            glBindVertexArray(0);
        } else if (dist_seams_vertices > 0) {
            glUseProgram(graphModule.pgm_.basic);
            glUniformMatrix4fv(glGetUniformLocation(graphModule.pgm_.basic, "uMVP"), 1, GL_FALSE, &orthoMVP[0][0]);
            glUniform1f(glGetUniformLocation(graphModule.pgm_.basic, "uScaleFactor"), 1.0f);
            glLineWidth(3.0f);
            glUniform4f(glGetUniformLocation(graphModule.pgm_.basic, "uColor"), 0.9f, 0.1f, 0.1f, 1.0f);
            glBindVertexArray(dist_seams_vao);
            glDrawArrays(GL_LINES, 0, dist_seams_vertices);
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    teardown(viewport);
    CHECKGLERROR();
}










