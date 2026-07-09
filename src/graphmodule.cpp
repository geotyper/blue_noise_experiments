#include "graphmodule.hpp"
#include <filesystem>
#include <vector>
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_FAILURE_USERMSG
#include "graphmodule.hpp"
#include "stb_image.h"

GraphModule::GraphModule()
    : img(nullptr)
{
    textures.source_texture.id = 0;
    textures.source_color_texture.id = 0;

    if(!InitSDL())
        printf("Some problems in inint SDL");

    if(!InitImGui())
        printf("Some problems in inint ImGui");

    shaderutils.InitGL();

    InitShaders();
    Setup();

}

bool GraphModule::InitShaders()
{

    /* Setup programs */
    char *src_buffer = new char[MAX_SHADER_BUFFERSIZE]();
    pgm_.basic = shaderutils.CreateRenderProgram((path_string+"shaders/"+ "basic/vs_basic.glsl").data(),
                                     (path_string+"shaders/"+ "basic/fs_basic.glsl").data(),
                                     src_buffer);

    pgm_.basic_instance = shaderutils.CreateRenderProgram((path_string+"shaders/"+ "basic/vs_basic_instance.glsl").data(),
                                     (path_string+"shaders/"+ "basic/fs_basic_instance.glsl").data(),
                                     src_buffer);

    pgm_.grid = shaderutils.CreateRenderProgram((path_string+"shaders/"+ "grid/vs_grid.glsl").data(),
                                    (path_string+"shaders/"+ "grid/fs_grid.glsl").data(),
                                    src_buffer);

    pgm_.terrain = shaderutils.CreateRenderProgram((path_string+"shaders/"+ "terrain/vs_terrain.glsl").data(),
                                    (path_string+"shaders/"+ "terrain/fs_terrain.glsl").data(),
                                    src_buffer);
    delete [] src_buffer;

    /* Shaders uniform location */
    ulocation_.basic.color        = shaderutils.GetUniformLocation(pgm_.basic, "uColor");
    ulocation_.basic.mvp          = shaderutils.GetUniformLocation(pgm_.basic, "uMVP");

    ulocation_.basic_instance.mvp           = shaderutils.GetUniformLocation(pgm_.basic_instance, "uMVP");
    ulocation_.basic_instance.modelView     = shaderutils.GetUniformLocation(pgm_.basic_instance, "uModelView");
    ulocation_.basic_instance.color        =  shaderutils.GetUniformLocation(pgm_.basic_instance, "uColor");
    ulocation_.basic_instance.scaleFactor   = shaderutils.GetUniformLocation(pgm_.basic_instance, "uScaleFactor");

    ulocation_.grid.mvp           = shaderutils.GetUniformLocation(pgm_.grid, "uMVP");
    ulocation_.grid.scaleFactor   = shaderutils.GetUniformLocation(pgm_.grid, "uScaleFactor");

    ulocation_.terrain.mvp           = shaderutils.GetUniformLocation(pgm_.terrain, "uMVP");
    ulocation_.terrain.modelView     = shaderutils.GetUniformLocation(pgm_.terrain, "uModelView");
    ulocation_.terrain.color        =  shaderutils.GetUniformLocation(pgm_.terrain, "uColor");
    ulocation_.terrain.scaleFactor   = shaderutils.GetUniformLocation(pgm_.terrain, "uScaleFactor");

    return true;
}

bool GraphModule::Setup()
{
    setup_grid_geometry();
    setup_wirecube_geometry();

    GLint max_tex_size = 16384;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_tex_size);
    max_samples_limit = std::min(static_cast<int>(max_tex_size), 30000);
    if (samples > (unsigned int)max_samples_limit) {
        samples = max_samples_limit;
    }

    //----------------- Picture file----------------------------------
    setup_texture_Source(path_string+"textures/"+ "bw4.jpg");
    //----------------------------------------------------------------
    return true;
}


bool GraphModule::InitSDL()
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0)
    {
        printf("Error: %s\n", SDL_GetError());
        return false;
    }

    const char* glsl_version = "#version 150";
    // Initialize rendering context
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);


   // SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 5);
   // SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 5);
   // SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 5);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_COMPATIBILITY );

    SDL_WindowFlags window_flags = (SDL_WindowFlags)(SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);

    screen = SDL_CreateWindow("SPH", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, mainScreenWidth, mainScreenHeight, window_flags);
    gContext = SDL_GL_CreateContext(screen);

    SDL_GL_MakeCurrent(screen, gContext);
    SDL_GL_SetSwapInterval(1);

    GLenum err;
    glewExperimental = GL_TRUE; // Please expose OpenGL 3.x+ interfaces
    err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Failed to init GLEW" << std::endl;
        SDL_GL_DeleteContext(gContext);
        SDL_DestroyWindow(screen);
        SDL_Quit();
        return true;
    }


    //Main loop flag
    bool quit = false;
    SDL_Event e;
    SDL_StartTextInput();

    int major, minor;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &major);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &minor);
    std::cout << "OpenGL version       | " << major << "." << minor << std::endl;
    std::cout << "GLEW version         | " << glewGetString(GLEW_VERSION) << std::endl;
    std::cout << "---------------------+-------" << std::endl;

    return true;
}

bool GraphModule::InitImGui()
{
    // Setup Dear ImGui context
       IMGUI_CHECKVERSION();
       ImGui::CreateContext();
       ImGui::LoadIniSettingsFromDisk("tempImgui.ini");
       ImGuiIO& io = ImGui::GetIO(); (void)io;
       static ImGuiStyle* style = &ImGui::GetStyle();
       style->Alpha = 1.00f; //0.75f

       io.WantCaptureMouse=true;
       //io.WantCaptureKeyboard=false;
       //io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
       //io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

       // Setup Dear ImGui style
       ImGui::StyleColorsDark();
       //ImGui::StyleColorsClassic();

       // Setup Platform/Renderer backends
       ImGui_ImplSDL2_InitForOpenGL(screen, gContext);
       ImGui_ImplOpenGL3_Init();

       return true;
}


void GraphModule::ClearRenderScreen(){
    if(clearScreen)
    {
        glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
}

void GraphModule::Render(glm::mat4x4 const &view, glm::mat4x4 const& viewProj){

    glm::mat4x4 mvp;
    glm::mat4x4 model;
    glm::vec4 color;

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    // -- SOLID OBJECTS

    //Grid
    if (debug_parameters_.show_grid)
      draw_grid(viewProj);

      //model=glm::translate(viewProj, glm::vec3(10.0,0,0));
     // model=glm::scale(model, glm::vec3(10.0,1.0,1.0));
     // draw_wirecube(viewProj, glm::vec4(1.0,1.0,1.0,1.0));

    // -- TRANSPARENT OBJECTS

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);

}


void GraphModule::GuiRender(GLuint* tex_index)
{
    // Start the Dear ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame(screen);
    ImGui::NewFrame();

    {
        ImGui::Begin("Mesh parameters");

            ImGui::Text("Framerate  : %.1f ms or %.1f Hz", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
            ImGui::Separator();

            ImGui::Checkbox("Run Simulation", &runSimulation);
            ImGui::Checkbox("Use Color (Experimental)", &use_color);
            if (use_color) {
                int tempPaletteColors = palette_colors;
                ImGui::SliderInt("Palette Colors (0=Full)", &tempPaletteColors, 0, 32);
                if (tempPaletteColors != palette_colors) {
                    palette_colors = tempPaletteColors;
                    if (palette_colors > 0 && palette_colors < 2) palette_colors = 2;
                    compute_color_palette(palette_colors);
                }
            }
            ImGui::Checkbox("Dark Background", &dark_background);

            int tempResolution=resolution;
            ImGui::SliderInt("resolution", &tempResolution, 1, 150);
            resolution=tempResolution;

            int tempSample=samples;
            ImGui::SliderInt("samples", &tempSample, 100, max_samples_limit);
            samples=tempSample;

            ImGui::SliderFloat("Max Radius", &stipple_radius, 0.0005f, 0.05f, "%.4f");

            ImGui::Checkbox("Sort Stipples (Small on Top)", &stipple_sort_by_size);
            ImGui::Checkbox("Enable Two-Pass Rendering", &stipple_two_passes);
            if (stipple_two_passes) {
                ImGui::SliderFloat("Split Size Threshold", &stipple_split_threshold, 0.05f, 1.95f, "%.2f");
                ImGui::SliderFloat("Scale Pass 1 (Large)", &stipple_scale_large, 0.1f, 3.0f, "%.2f");
                ImGui::SliderFloat("Scale Pass 2 (Small)", &stipple_scale_small, 0.1f, 3.0f, "%.2f");
            }

            ImGui::Separator();
            ImGui::Checkbox("GPU Local Repulsion", &gpu_local_repulsion);
            if (gpu_local_repulsion) {
                ImGui::SliderFloat("GPU Repulsion Radius", &gpu_repulsion_radius, 0.005f, 0.05f, "%.4f");
                ImGui::SliderFloat("GPU Repulsion Force", &gpu_repulsion_force, 0.1f, 2.0f, "%.2f");
                ImGui::SliderInt("GPU Repulsion Iterations", &gpu_repulsion_iterations, 1, 10);
            }
            ImGui::Checkbox("Area-Constrained Repulsion", &repulsion_area_constrained);

            ImGui::Separator();
            ImGui::Checkbox("Active Self-Propelled Stipples", &stipple_active_propulsion);
            if (stipple_active_propulsion) {
                ImGui::SliderFloat("Propulsion Speed (v0)", &stipple_propulsion_v0, 0.0f, 0.05f, "%.4f");
                ImGui::SliderFloat("Rotational Diffusion (Dr)", &stipple_rotational_diffusion, 0.0f, 5.0f, "%.2f");
            }

            if(ImGui::Button("Next Step"))
                    nextStep=true;

            ImGui::Separator();

            // File selection
            static std::vector<std::string> texture_files;
            static int selected_texture_idx = -1;
            static bool files_loaded = false;

            if (!files_loaded) {
                std::string textures_path = path_string + "textures";
                try {
                    for (const auto& entry : std::filesystem::directory_iterator(textures_path)) {
                        if (entry.is_regular_file()) {
                            std::string ext = entry.path().extension().string();
                            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                            if (ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bmp") {
                                texture_files.push_back(entry.path().filename().string());
                            }
                        }
                    }
                    std::sort(texture_files.begin(), texture_files.end());
                    
                    // Try to find currently loaded image or default "bw4.jpg"
                    for (size_t i = 0; i < texture_files.size(); ++i) {
                        if (texture_files[i] == "bw4.jpg") {
                            selected_texture_idx = static_cast<int>(i);
                            break;
                        }
                    }
                    if (selected_texture_idx == -1 && !texture_files.empty()) {
                        selected_texture_idx = 0;
                    }
                } catch (...) {
                    // Fallback
                }
                files_loaded = true;
            }

            if (!texture_files.empty() && selected_texture_idx != -1) {
                std::vector<const char*> items;
                for (const auto& f : texture_files) {
                    items.push_back(f.c_str());
                }
                
                int current_idx = selected_texture_idx;
                if (ImGui::Combo("Source Image", &current_idx, items.data(), items.size())) {
                    selected_texture_idx = current_idx;
                    std::string new_file = path_string + "textures/" + texture_files[selected_texture_idx];
                    setup_texture_Source(new_file);
                }
            }

        ImGui::End();

        ImGui::Begin("Distributed Noise (Wang Tiles)");
            ImGui::Checkbox("Show Distributed Noise", &show_distributed_noise);
            if (show_distributed_noise) {
                ImGui::Separator();
                
                ImGui::SliderFloat("Base Poisson Radius", &distributed_r_base, 0.015f, 0.08f, "%.3f");
                ImGui::SliderFloat("Edge Poisson Radius", &distributed_r_edge, 0.015f, 0.08f, "%.3f");
                
                if (ImGui::Button("Precompute Wang Tiles")) {
                    distributed_trigger_precompute = true;
                    distributed_precomputed = false;
                }
                
                ImGui::Separator();
                ImGui::RadioButton("Unmerged (Seams Visible)", &distributed_tiling_mode, 0);
                ImGui::RadioButton("Merged (Seamless)", &distributed_tiling_mode, 1);
                
                ImGui::SliderInt("Grid Size", &distributed_grid_size, 1, 5);
                ImGui::SliderFloat("Density Scale", &distributed_density_scale, 0.1f, 3.0f, "%.2f");
                ImGui::Checkbox("Show Seam Lines", &distributed_show_seams);
                ImGui::Checkbox("Show Single Tile Seam Construction", &distributed_show_single_tile);
                
                ImGui::Separator();
                ImGui::Checkbox("Enable Local Repulsion", &distributed_local_repulsion);
                if (distributed_local_repulsion) {
                    ImGui::SliderFloat("Repulsion Radius", &distributed_repulsion_radius, 0.005f, 0.05f, "%.4f");
                    ImGui::SliderFloat("Repulsion Force", &distributed_repulsion_force, 0.1f, 2.0f, "%.2f");
                    ImGui::SliderInt("Repulsion Iterations", &distributed_repulsion_iterations, 1, 20);
                }
                
                ImGui::Separator();
                ImGui::Checkbox("Trace Seams with Points", &distributed_trace_seams_with_points);
                if (distributed_trace_seams_with_points) {
                    ImGui::SliderFloat("Seam Point Size", &distributed_seam_point_size, 0.001f, 0.03f, "%.4f");
                    ImGui::SliderFloat("Seam Point Spacing", &distributed_seam_point_spacing, 0.002f, 0.05f, "%.4f");
                }

                ImGui::Separator();
                if (distributed_precomputed) {
                    ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "Wang Tiles Precomputed.");
                } else {
                    ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), "Please precompute Wang Tiles first.");
                }
            }
        ImGui::End();

        ImVec2 uv0 = ImVec2(10.0f/256.0f, 10.0f/256.0f);

        // Normalized coordinates of pixel (110,210) in a 256x256 texture.
        ImVec2 uv1 = ImVec2((10.0f+100.0f)/256.0f, (10.0f+200.0f)/256.0f);

        ImGui::Begin("Texture Source file viewer");
           static float zoom_src = 1.0f;
           ImGui::SliderFloat("Zoom", &zoom_src, 0.1f, 3.0f, "%.2fx");
           ImGui::Text("pointer = %p",   (void*)(intptr_t)textures.source_color_texture.id);
           ImGui::Text("size = %d x %d", textures.source_color_texture.width, textures.source_color_texture.height);
           ImGui::Image((void*)(intptr_t)textures.source_color_texture.id, 
                        ImVec2(textures.source_color_texture.width * zoom_src, 
                               textures.source_color_texture.height * zoom_src));
        ImGui::End();

        ImGui::Begin("Texture voronoi color viewer");
           static float zoom_vc = 1.0f;
           ImGui::SliderFloat("Zoom", &zoom_vc, 0.1f, 3.0f, "%.2fx");
           ImGui::Text("pointer = %p",   (void*)(intptr_t)tex_index[0]);
           ImGui::Text("size = %d x %d", textures.source_texture.width, textures.source_texture.height);
           ImGui::Image((void*)(intptr_t)tex_index[0], 
                        ImVec2(textures.source_texture.width * zoom_vc, 
                               textures.source_texture.height * zoom_vc));
        ImGui::End();

        ImGui::Begin("Texture voronoi depth viewer");
           static float zoom_vd = 1.0f;
           ImGui::SliderFloat("Zoom", &zoom_vd, 0.1f, 3.0f, "%.2fx");
           ImGui::Text("pointer = %p",   (void*)(intptr_t)tex_index[1]);
           ImGui::Text("size = %d x %d", textures.source_texture.width, textures.source_texture.height);
           ImGui::Image((void*)(intptr_t)tex_index[1], 
                        ImVec2(textures.source_texture.width * zoom_vd, 
                               textures.source_texture.height * zoom_vd));
        ImGui::End();

        ImGui::Begin("Texture stipples viewer");
           static float zoom_st = 1.0f;
           ImGui::SliderFloat("Zoom", &zoom_st, 0.1f, 3.0f, "%.2fx");
           ImGui::Text("pointer = %p",   (void*)(intptr_t)tex_index[2]);
           ImGui::Text("size = %d x %d", textures.source_texture.width, textures.source_texture.height);
           ImGui::Image((void*)(intptr_t)tex_index[2], 
                        ImVec2(textures.source_texture.width * zoom_st, 
                               textures.source_texture.height * zoom_st));
        ImGui::End();

        ImGui::Begin("Texture quad viewer");
           static float zoom_q = 1.0f;
           ImGui::SliderFloat("Zoom", &zoom_q, 0.1f, 3.0f, "%.2fx");
           ImGui::Text("pointer = %p",   (void*)(intptr_t)tex_index[3]);
           ImGui::Text("size = %d x %d", textures.source_texture.width, textures.source_texture.height);
           ImGui::Image((void*)(intptr_t)tex_index[3], 
                        ImVec2(textures.source_texture.width * zoom_q, 
                               textures.source_texture.height * zoom_q));
        ImGui::End();
    }

    // Rendering
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}



void GraphModule::CloseRender()
{
    //close program, return true

    glDeleteVertexArrays(1u, &geo_.grid.vao);
    glDeleteVertexArrays(1u, &geo_.wirecube.vao);
    glDeleteVertexArrays(1u, &geo_.sphere2.vao);
    glDeleteBuffers(1u, &geo_.grid.vbo);
    glDeleteBuffers(1u, &geo_.wirecube.vbo);
    glDeleteBuffers(1u, &geo_.wirecube.ibo);
    glDeleteBuffers(1u, &geo_.sphere2.vbo);
    glDeleteBuffers(1u, &geo_.sphere2.vbo_n);
    glDeleteBuffers(1u, &geo_.sphere2.ibo);

    SDL_StopTextInput();
    SDL_DestroyWindow(screen);
    screen = NULL;
    SDL_Quit();

}

void  GraphModule::HandleEvents(SDL_Event e, TEventData& camera_event){

   bool &bRotatePressed = camera_event.bRotatePressed;
   if(e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_RIGHT)
       bRotatePressed=true;
   if(e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_RIGHT)
       bRotatePressed=false;
   //bRotatePressed = bRotatePressed || (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_RIGHT);
  // bRotatePressed = bRotatePressed && (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_RIGHT);

   bool &bTranslatePressed = camera_event.bTranslatePressed;
   if(e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_MIDDLE)
       bTranslatePressed=true;
   if(e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_MIDDLE)
       bTranslatePressed=false;
   //bTranslatePressed = bTranslatePressed || (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_MIDDLE);
   //bTranslatePressed = bTranslatePressed && (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_MIDDLE);

   if(e.type==SDL_MOUSEMOTION){
       camera_event.mouseX = static_cast<float>(e.motion.x);
       camera_event.mouseY = static_cast<float>(e.motion.y);
       camera_event.bMouseMove = true;
   }

   if(e.type==SDL_MOUSEWHEEL)
   {
       camera_event.wheelDelta=0.5f*e.wheel.y;
   }

   if (e.type == SDL_KEYDOWN){
       if (e.key.keysym.sym == SDLK_LCTRL){
           bTranslatePressed=true;
       }
   }

   if (e.type == SDL_KEYUP){
       if (e.key.keysym.sym == SDLK_LCTRL){
           bTranslatePressed=false;
       }
   }

}



void GraphModule::setup_grid_geometry() {
  // size taken in world space
  float const world_size = 1.0f;

  unsigned int const &res          = 32u; //static_cast<unsigned int>(gpu_particle_->simulation_box_size()) / 2u;
  unsigned int const &num_vertices = 4u * (res + 1u);
  unsigned int const num_component = 2u;
  unsigned int const buffersize    = num_vertices * num_component;
  std::vector<float> vertices(buffersize);

  geo_.grid.resolution = res;
  geo_.grid.nvertices  = static_cast<GLsizei>(num_vertices); //

  float const cell_padding = world_size / res;
  float const offset = cell_padding * (res/2.0f);

  for (unsigned int i=0u; i<=res; ++i) {
    unsigned int const index = 4u * num_component * i;
    float const cursor = cell_padding * i - offset;

    // horizontal lines
    vertices[index + 0u] = - offset;
    vertices[index + 1u] = cursor;
    vertices[index + 2u] = + offset;
    vertices[index + 3u] = cursor;
    // vertical lines
    vertices[index + 4u] = cursor;
    vertices[index + 5u] = - offset;
    vertices[index + 6u] = cursor;
    vertices[index + 7u] = + offset;
  }

  // Allocate Storage.
  glGenBuffers(1u, &geo_.grid.vbo);
  glBindBuffer(GL_ARRAY_BUFFER, geo_.grid.vbo);
    GLsizeiptr const bytesize = static_cast<GLsizeiptr>(vertices.size() * sizeof(vertices[0u]));
    glBufferStorage(GL_ARRAY_BUFFER, bytesize, vertices.data(), 0);
  glBindBuffer(GL_ARRAY_BUFFER, 0u);

  // Set attribute locations.
  glGenVertexArrays(1u, &geo_.grid.vao);
  glBindVertexArray(geo_.grid.vao);
  {
    size_t const attrib_size = num_component * sizeof(vertices[0u]);
    glBindVertexBuffer(0, geo_.grid.vbo, 0u, attrib_size);
    {
      size_t const attrib_pos = 0u;
      glVertexAttribFormat(attrib_pos, num_component, GL_FLOAT, GL_FALSE, 0);
      glVertexAttribBinding(attrib_pos, 0);
      glEnableVertexAttribArray(attrib_pos);
    }
  }
  glBindVertexArray(0u);
}

void GraphModule::setup_wirecube_geometry() {
  // Setup the wireframe cube

  float const world_size = 1.0f;
  float const c = 0.5f * world_size;

  std::array<float, 24> const vertices = {
    {+c, +c, +c,   +c, -c, +c,   +c, -c, -c,   +c, +c, -c,
    -c, +c, +c,   -c, -c, +c,   -c, -c, -c,   -c, +c, -c}
  };

  std::array<unsigned char, 24> const indices = {
    {0, 1, 1, 2, 2, 3, 3, 0,
    4, 5, 5, 6, 6, 7, 7, 4,
    0, 4, 1, 5, 2, 6, 3, 7}
  };

  // Vertices storage.
  GLsizeiptr bytesize(0);
  glGenBuffers(1u, &geo_.wirecube.vbo);
  glBindBuffer(GL_ARRAY_BUFFER, geo_.wirecube.vbo);
    bytesize = vertices.size() * sizeof(vertices[0u]);
    glBufferStorage(GL_ARRAY_BUFFER, bytesize, vertices.data(), 0);
  glBindBuffer(GL_ARRAY_BUFFER, 0u);

  // Indices storage.
  glGenBuffers(1u, &geo_.wirecube.ibo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geo_.wirecube.ibo);
    bytesize = indices.size() * sizeof(indices[0u]);
    glBufferStorage(GL_ELEMENT_ARRAY_BUFFER, bytesize, indices.data(), 0);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0u);

  // Rendering attributes.
  glGenVertexArrays(1u, &geo_.wirecube.vao);
  glBindVertexArray(geo_.wirecube.vao);
  {
    // Positions
    unsigned int const attrib_pos = 0u;
    glBindVertexBuffer(attrib_pos, geo_.wirecube.vbo, 0, 3u*sizeof(vertices[0u]));
    glVertexAttribFormat(attrib_pos, 3, GL_FLOAT, GL_FALSE, 0);
    glVertexAttribBinding(attrib_pos, 0);
    glEnableVertexAttribArray(attrib_pos);

    // Enable element array
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geo_.wirecube.ibo);
  }
  glBindVertexArray(0u);

  // Element array parameters.
  geo_.wirecube.nindices = static_cast<unsigned int>(indices.size());
  geo_.wirecube.indices_type = GL_UNSIGNED_BYTE;

  CHECKGLERROR();
}

GLuint GraphModule::texture_new()
{
    GLuint tex;
    glGenTextures(1, &tex);

    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    return tex;
}

GLuint GraphModule::texture_newLiner()
{
    GLuint tex;
    glGenTextures(1, &tex);

    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}

void GraphModule::setup_texture_Source(std::string filename) {
    if (img != nullptr) {
        stbi_image_free(img);
        img = nullptr;
    }
    if (textures.source_texture.id != 0) {
        glDeleteTextures(1, &textures.source_texture.id);
        textures.source_texture.id = 0;
    }
    if (textures.source_color_texture.id != 0) {
        glDeleteTextures(1, &textures.source_color_texture.id);
        textures.source_color_texture.id = 0;
    }

   // stbi_set_flip_vertically_on_load(true);
    int widths, heights, nrChannels;
    img =(char*) stbi_load(filename.c_str(), &textures.source_texture.width, &textures.source_texture.height, &nrChannels, 1);

    if (img == NULL)
    {
        fprintf(stderr, "Error loading image: %s\n", stbi_failure_reason());
        exit(-1);
    }
    else if ((unsigned)textures.source_texture.width> UINT16_MAX || (unsigned)textures.source_texture.height > UINT16_MAX)
    {
        fprintf(stderr, "Error: image is too large (%i x %i)\n", textures.source_texture.width, textures.source_texture.height);
        exit(-1);
    }

    textures.source_texture.id=texture_new();

    GLsizei const w = static_cast<GLsizei>(textures.source_texture.width);
    GLsizei const h = static_cast<GLsizei>(textures.source_texture.height);

    glBindTexture(GL_TEXTURE_2D,   textures.source_texture.id);
    glTexImage2D(GL_TEXTURE_2D, 0,  GL_RED, w, h, 0,  GL_RED,  GL_UNSIGNED_BYTE, img);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_R, GL_RED);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_G, GL_RED);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, GL_RED);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_A, GL_ONE);

    glBindTexture(GL_TEXTURE_2D, 0u);

    // Load original color texture
    int color_w, color_h, color_channels;
    unsigned char* color_img_data = stbi_load(filename.c_str(), &color_w, &color_h, &color_channels, 3);
    if (color_img_data != nullptr) {
        color_pixels.assign(color_img_data, color_img_data + (color_w * color_h * 3));

        textures.source_color_texture.id = texture_new();
        textures.source_color_texture.width = color_w;
        textures.source_color_texture.height = color_h;
        glBindTexture(GL_TEXTURE_2D, textures.source_color_texture.id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, color_w, color_h, 0, GL_RGB, GL_UNSIGNED_BYTE, color_img_data);
        glBindTexture(GL_TEXTURE_2D, 0);
        stbi_image_free(color_img_data);

        if (palette_colors > 0) {
            compute_color_palette(palette_colors);
        }
    } else {
        color_pixels.clear();
        color_palette.clear();
    }

    CHECKGLERROR();

    //stbi_image_free(img);

}

void GraphModule::draw_grid(glm::mat4x4 const &mvp) {
  float constexpr kDefaultSimulationVolumeSize = 128.0f;
  glUseProgram(pgm_.grid);
  {
    glUniformMatrix4fv(ulocation_.grid.mvp, 1, GL_FALSE, glm::value_ptr(mvp));
    glUniform1f(ulocation_.grid.scaleFactor, kDefaultSimulationVolumeSize);

    glBindVertexArray(geo_.grid.vao);
      glDrawArrays(GL_LINES, 0, geo_.grid.nvertices);
    glBindVertexArray(0u);
  }
  glUseProgram(0u);

  CHECKGLERROR();
}


void GraphModule::draw_wirecube(glm::mat4x4 const &mvp, glm::vec4 const &color) {
  glUseProgram(pgm_.basic);
  {
    glUniformMatrix4fv(ulocation_.basic.mvp, 1, GL_FALSE, glm::value_ptr(mvp));
    glUniform4fv(ulocation_.basic.color, 1u, glm::value_ptr(color));

    glBindVertexArray(geo_.wirecube.vao);
      glDrawElements(GL_LINES, geo_.wirecube.nindices, geo_.wirecube.indices_type, nullptr);
    glBindVertexArray(0u);
  }
  glUseProgram(0u);

  CHECKGLERROR();
}


void GraphModule::draw_sphere2(glm::mat4x4 const &mvp, glm::vec4 const &color, bool bFill) {
  GLenum mode = (bFill) ? GL_TRIANGLE_STRIP : GL_LINES;

  glm::mat4x4 model(1.0);

  glEnable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);

  glEnable(GL_COLOR_MATERIAL);
  glEnable(GL_LIGHTING);

  model=glm::translate(mvp, glm::vec3(0.0,0,0));
  model=glm::scale(model, glm::vec3(1.0,1.0,1.0));

  glUseProgram(pgm_.terrain);
  {
      glUniformMatrix4fv(ulocation_.terrain.mvp, 1, GL_FALSE, glm::value_ptr(mvp));
      glUniformMatrix4fv(ulocation_.terrain.modelView, 1, GL_FALSE, glm::value_ptr(model));
      glUniform4fv(ulocation_.terrain.color, 1u, glm::value_ptr(color));
      glUniform1f(ulocation_.terrain.scaleFactor, kDefaultSimulationVolumeSize);

     glBindVertexArray(geo_.sphere2.vao);
            glDrawElements(GL_TRIANGLES, geo_.sphere2.nindices , GL_UNSIGNED_INT, 0);
     glBindVertexArray(0u);

  }
  glUseProgram(0u);

  CHECKGLERROR();
}

void GraphModule::compute_color_palette(int k) {
    color_palette.clear();
    if (k <= 0 || color_pixels.empty()) return;

    // 1. Subsample pixels to make it extremely fast
    struct Pixel { float r, g, b; };
    std::vector<Pixel> sample_pixels;
    int total_pixels = color_pixels.size() / 3;
    int step = std::max(1, total_pixels / 1000); // Subsample to ~1000 pixels
    for (int i = 0; i < total_pixels; i += step) {
        sample_pixels.push_back({
            color_pixels[3 * i + 0] / 255.0f,
            color_pixels[3 * i + 1] / 255.0f,
            color_pixels[3 * i + 2] / 255.0f
        });
    }

    if (sample_pixels.empty()) return;

    // 2. Initialize centroids
    std::vector<Pixel> centroids(k);
    for (int i = 0; i < k; i++) {
        int idx = rand() % sample_pixels.size();
        centroids[i] = sample_pixels[idx];
    }

    // 3. K-Means iterations
    const int max_iters = 10;
    std::vector<int> assignments(sample_pixels.size(), 0);

    for (int iter = 0; iter < max_iters; iter++) {
        bool changed = false;
        for (size_t p = 0; p < sample_pixels.size(); p++) {
            float min_dist = FLT_MAX;
            int best_centroid = 0;
            for (int c = 0; c < k; c++) {
                float dr = sample_pixels[p].r - centroids[c].r;
                float dg = sample_pixels[p].g - centroids[c].g;
                float db = sample_pixels[p].b - centroids[c].b;
                float dist = dr*dr + dg*dg + db*db;
                if (dist < min_dist) {
                    min_dist = dist;
                    best_centroid = c;
                }
            }
            if (assignments[p] != best_centroid) {
                assignments[p] = best_centroid;
                changed = true;
            }
        }

        if (!changed && iter > 0) break;

        std::vector<Pixel> sums(k, {0.0f, 0.0f, 0.0f});
        std::vector<int> counts(k, 0);
        for (size_t p = 0; p < sample_pixels.size(); p++) {
            int c = assignments[p];
            sums[c].r += sample_pixels[p].r;
            sums[c].g += sample_pixels[p].g;
            sums[c].b += sample_pixels[p].b;
            counts[c]++;
        }

        for (int c = 0; c < k; c++) {
            if (counts[c] > 0) {
                centroids[c].r = sums[c].r / counts[c];
                centroids[c].g = sums[c].g / counts[c];
                centroids[c].b = sums[c].b / counts[c];
            } else {
                int idx = rand() % sample_pixels.size();
                centroids[c] = sample_pixels[idx];
            }
        }
    }

    for (int c = 0; c < k; c++) {
        color_palette.push_back(glm::vec3(centroids[c].r, centroids[c].g, centroids[c].b));
    }
}

