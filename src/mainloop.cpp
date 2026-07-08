#include "mainloop.hpp"

MainLoop::MainLoop():deltatime_(0.0f), config(path_string+"config.txt")
{

    std::setbuf(stderr, nullptr);
    std::srand(static_cast<uint32_t>(std::time(nullptr)));

    camera_event.wheelDelta = 0.0f;
    camera_event.mouseX = 0.0f;
    camera_event.mouseY = 0.0f;
    camera_event.bMouseMove = false;
    camera_event.bRotatePressed = false;
    camera_event.bTranslatePressed = false;


    /* Camera setup. */
    camera_.dolly(295.0f);

    int const w  = static_cast<int>(graphModule.mainScreenWidth);
    int const h = static_cast<int>(graphModule.mainScreenHeight);


    /* Setup the projection matrix */
    float const aspectRatio = w / static_cast<float>(h);
    matrix_.proj = glm::perspective(
      glm::radians(60.0f), aspectRatio, 0.01f, 2000.0f
    );

    /* Start the chrono. */
    time_ = std::chrono::steady_clock::now();

    setup();
}

bool MainLoop::Step(float deltaTime, int interTick)
{
    return true;
}

bool MainLoop::RunLoop()
{
    std::cout << "Running main loop" << std::endl;
    bool running = true;
    static Uint32 lastFrameEventTime = 0;
    const Uint32 debounceTime = 100; // 100ms

    int interTick=0;

    bool done = false;
    while (!done)
    {
        static GLuint last_texture_id = graphModule.textures.source_texture.id;
        static uint last_resolution = graphModule.resolution;
        static uint last_samples = graphModule.samples;

        if (graphModule.textures.source_texture.id != last_texture_id ||
            graphModule.resolution != last_resolution ||
            graphModule.samples != last_samples)
        {
            last_texture_id = graphModule.textures.source_texture.id;
            last_resolution = graphModule.resolution;
            last_samples = graphModule.samples;

            solverNoise.cleanup();
            solverNoise.resolution = graphModule.resolution;
            solverNoise.samples = graphModule.samples;
            configureVoronoi();
        }

        camera_event.bMouseMove = false;
        camera_event.wheelDelta = 0.0f;
        Uint32 curTime = SDL_GetTicks();
        while (SDL_PollEvent(&graphModule.event))
        {
            ImGui_ImplSDL2_ProcessEvent(&graphModule.event);
            ImGuiIO& io = ImGui::GetIO();
            if (graphModule.event.type == SDL_QUIT)
            {
                done = true;
                ImGui::SaveIniSettingsToDisk("tempImgui.ini");
            }
            if (graphModule.event.type == SDL_WINDOWEVENT && graphModule.event.window.event == SDL_WINDOWEVENT_CLOSE && graphModule.event.window.windowID == SDL_GetWindowID(graphModule.screen))
                done = true;
            else
            {
                graphModule.HandleEvents(graphModule.event, camera_event);
            }
        }

        /* Update chrono and calculate deltatim */
        update_time();

        /* Camera event handling and matrices update */
        update_camera();
        /* Clean Screen */
        graphModule.ClearRenderScreen();

        //graphModule.Render(matrix_.view, matrix_.viewProj);


        if (graphModule.show_distributed_noise)
        {
            if (graphModule.distributed_trigger_precompute)
            {
                solverNoise.precompute_distributed_noise(graphModule.distributed_r_base, graphModule.distributed_r_edge);
                graphModule.distributed_trigger_precompute = false;
                graphModule.distributed_precomputed = true;
            }
            
            if (graphModule.distributed_precomputed)
            {
                solverNoise.update_distributed_noise(graphModule,
                                                     graphModule.distributed_grid_size, 
                                                     graphModule.distributed_tiling_mode, 
                                                     graphModule.distributed_show_single_tile, 
                                                     graphModule.distributed_show_seams);

                if (graphModule.runSimulation || graphModule.nextStep)
                {
                    Step(deltatime_, interTick);
                    graphModule.nextStep = false;

                    solverNoise.voronoi_draw(graphModule);
                    solverNoise.sum_draw(graphModule);
                    solverNoise.feedback_draw(graphModule);

                    solverNoise.draw_quad(graphModule);
                    solverNoise.stipples_draw(graphModule);

                    interTick++;
                }
                
                solverNoise.distributed_draw(graphModule);
            }
        }
        else
        {
            if (solverNoise.samples != graphModule.samples) {
                configureVoronoi();
            }

            if(graphModule.runSimulation || graphModule.nextStep)
            {
                Step(deltatime_, interTick);
                graphModule.nextStep=false;

                solverNoise.voronoi_draw(graphModule);
                solverNoise.sum_draw(graphModule);
                solverNoise.feedback_draw(graphModule);

                solverNoise.draw_quad(graphModule);

                solverNoise.stipples_draw(graphModule);

                interTick++;
            }
        }


        {
            graphModule.tex_index[0]=solverNoise.dataProcessor.voronoi.tex;
            graphModule.tex_index[1]=solverNoise.dataProcessor.voronoi.depth;
            graphModule.tex_index[2]=solverNoise.dataProcessor.renderscreenStipples.textureColorbuffer;
            graphModule.tex_index[3]=solverNoise.dataProcessor.renderscreenQuad.textureColorbuffer;
        }
        graphModule.GuiRender(graphModule.tex_index);




        SDL_GL_SwapWindow(graphModule.screen); //update window

        tick++;
    }

    graphModule.CloseRender();

    return true;
}


void MainLoop::configureVoronoi()
{
    solverNoise.voronoi_new(graphModule);
    solverNoise.sum_new(graphModule);
    solverNoise.feedback_new(graphModule);

    solverNoise.add_setup(graphModule);

    solverNoise.stipples_new(graphModule);

}



void MainLoop::setup()
{
    configureVoronoi();
}




void MainLoop::update_camera() {

  camera_.event(
    camera_event.bMouseMove, camera_event.bTranslatePressed, camera_event.bRotatePressed,
    camera_event.mouseX, camera_event.mouseY, camera_event.wheelDelta
  );

  /* Compute the view matrix */
  matrix_.view = glm::mat4(1.0f);
  matrix_.view = glm::lookAt(glm::vec3(0.0f, 0.65f*camera_.dolly(), camera_.dolly()),
                             glm::vec3(0.0f, 0.0f, 0.0f),
                             glm::vec3(0.0f, 1.0f, 0.0f));
  matrix_.view =glm::translate(matrix_.view, glm::vec3(camera_.translate_x(), camera_.translate_y(), 0.0f));
  matrix_.view = glm::rotate(
    glm::rotate(matrix_.view, camera_.yaw(), glm::vec3(1.0f, 0.0f, 0.0f)),
    camera_.pitch(), glm::vec3(0.0f, 1.0f, 0.0f)
  );

  /* Update the viewproj matrix */
  matrix_.viewProj = matrix_.proj * matrix_.view;
}

void MainLoop::update_time() {
  std::chrono::steady_clock::time_point tick = std::chrono::steady_clock::now();
  std::chrono::duration<double> time_span = std::chrono::duration_cast<std::chrono::duration<double>>(tick - time_);
  time_ = tick;

  deltatime_ = static_cast<float>(time_span.count());
}
