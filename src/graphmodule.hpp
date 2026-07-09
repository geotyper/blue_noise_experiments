#ifndef GRAPHMODULE_HPP
#define GRAPHMODULE_HPP

#pragma once

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "Constants.hpp"

#include "imgui.h"
#include "imgui_impl_sdl.h"
#include "imgui_impl_opengl3.h"

#include <SDL2/SDL.h>
#include "iostream"
#include "support/shaderutils.hpp"

#include "vector"
#include "array"
#include "stdio.h"

#include "support/Icosphere.h"



class GraphModule
{
public:
    GraphModule();

    ShaderUtils shaderutils;
    char* img;

    struct DebugParameters_t {
      bool show_grid = true;
      bool coordinates = true;
      bool show_simulation_volume = true;
      bool freeze = false;
    };

    uint resolution=resolution_init;
    uint samples= samples_init;

    DebugParameters_t debug_parameters_;

    bool InitSDL();
    bool InitImGui();
    bool InitShaders();

    bool show_demo_window = true;
    bool show_another_window = false;
    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

    int mainScreenWidth=2100;
    int mainScreenHeight=1500;

    float f = 0.0f;
    int counter = 0;

    SDL_Window* screen = NULL;
    SDL_GLContext gContext;
    SDL_Event event;

    GLuint tex_index[4]= {0,0,0,0};

    void GuiRender(GLuint* tex_index);
    void CloseRender();

    bool runSimulation=false;
    bool restartSimulation=false;
    bool clearScreen=true;
    bool use_color=false;
    bool dark_background=false;
    int palette_colors = 0;
    float stipple_radius = 0.0065f;
    int max_samples_limit = 30000;
    std::vector<unsigned char> color_pixels;
    std::vector<glm::vec3> color_palette;
    void compute_color_palette(int k);

    bool nextStep=false;
    bool drawMesh=true;

    void ClearRenderScreen();


    struct {
        struct {
            GLuint vao;
            GLuint vbo;
            GLsizei nvertices;
            unsigned int resolution;
        } grid;

        struct {
            GLuint vao;
            GLuint vbo;
            GLuint ibo;
            GLenum indices_type;
            GLsizei nindices;
        } wirecube;

        struct {
            GLuint vao;
            GLuint vbo;
            GLuint vbo_n;
            GLuint ibo;
            GLsizei nvertices;
            GLenum indices_type;
            GLsizei nindices;
            unsigned int resolution;
        } sphereInstaced;

        struct {
            GLuint vao;
            GLuint vbo;
            GLuint ibo;
            GLsizei nvertices;
            GLenum indices_type;
            GLsizei nindices;
            unsigned int resolution;
        } terrain;

        struct {
            GLuint vao;
            GLuint vbo;
            GLuint vbo_n;
            GLuint ibo;
            GLsizei nvertices;
            GLenum indices_type;
            GLsizei nindices;
            unsigned int resolution;
        } sphere2;
    } geo_;

    struct {
        GLuint basic;
        GLuint basic_instance;
        GLuint grid;
        GLuint terrain;
    } pgm_;

    struct {
        struct {
            GLint mvp;
            GLint color;
        } basic;
        struct {
            GLint mvp;
            GLint scaleFactor;
        } grid;
        struct {
            GLint mvp;
            GLint modelView;
            GLint color;
            GLint scaleFactor;
        } terrain;
        struct {
            GLint mvp;
            GLint modelView;
            GLint color;
            GLint scaleFactor;
        } basic_instance;
    } ulocation_;

    struct{
        struct{
            GLuint id;
            int width;
            int height;
        } source_texture;

        struct{
            GLuint id;
            int width;
            int height;
        } source_color_texture;

        struct{
            GLuint id;
            int width;
            int height;
        } img;

        struct{
            GLuint id;
            int width;
            int height;
        } depth;

        struct{
            GLuint id;
            int width;
            int height;
        } tex;
    } textures;


    void setup_grid_geometry();
    void setup_wirecube_geometry();
    void draw_wirecube(const glm::mat4x4 &mvp, const glm::vec4 &color);
    void draw_grid(const glm::mat4x4 &mvp);
    void HandleEvents(SDL_Event e, TEventData &camera_event);
    void Render(const glm::mat4x4 &view, const glm::mat4x4 &viewProj);

    bool Setup();

    void draw_sphere2(const glm::mat4x4 &mvp, const glm::vec4 &color, bool bFill);

    void setup_texture_Source(std::string filename);
    GLuint texture_new();


    GLuint texture_newLiner();

    // Distributed Noise & Wang Tiling Parameters
    bool show_distributed_noise = false;
    int distributed_tiling_mode = 1; // 0 = Unmerged, 1 = Merged
    int distributed_grid_size = 3;    // Grid size (e.g. 3x3)
    bool distributed_show_seams = false;
    bool distributed_show_single_tile = false;
    bool distributed_precomputed = false;
    float distributed_r_base = 0.035f;
    float distributed_r_edge = 0.035f;
    bool distributed_trigger_precompute = false;
    float distributed_density_scale = 1.0f;

    // Local Repulsion & Seam Tracing Options
    bool distributed_local_repulsion = false;
    float distributed_repulsion_radius = 0.015f;
    float distributed_repulsion_force = 0.5f;
    int distributed_repulsion_iterations = 5;

    bool distributed_trace_seams_with_points = false;
    float distributed_seam_point_size = 0.005f;
    float distributed_seam_point_spacing = 0.01f;

    // Stipple Sorting & Two-Pass Rendering Parameters
    bool stipple_sort_by_size = false;
    bool stipple_two_passes = false;
    float stipple_split_threshold = 0.5f;
    float stipple_scale_large = 1.2f;
    float stipple_scale_small = 0.8f;

    // GPU Local Repulsion Parameters
    bool gpu_local_repulsion = false;
    float gpu_repulsion_radius = 0.015f;
    float gpu_repulsion_force = 0.5f;
    int gpu_repulsion_iterations = 1;

    // Area-Constrained / Adaptive Repulsion
    bool repulsion_area_constrained = false;

    // Active Self-Propelled Stipples
    bool stipple_active_propulsion = false;
    float stipple_propulsion_v0 = 0.0f;
    float stipple_rotational_diffusion = 0.5f;
};

#endif // GRAPHMODULE_HPP
