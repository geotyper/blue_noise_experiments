#ifndef MAINLOOP_HPP
#define MAINLOOP_HPP

#pragma once

#include <chrono>
#include "glm/mat4x4.hpp"

#include "support/arcball_camera.hpp"

#include "Constants.hpp"
#include "graphmodule.hpp"
#include "support/ConfigParser.h"
#include "solver.hpp"

class MainLoop
{
public:
    MainLoop();

    GraphModule graphModule;
    Solver solverNoise;

    bool RunLoop();

    ArcBallCamera camera_;

    struct {
      glm::mat4x4 view;
      glm::mat4x4 proj;
      glm::mat4x4 viewProj;
    } matrix_;

    std::chrono::steady_clock::time_point time_;
    float deltatime_;

    void update_camera();
    void update_time();

    TEventData camera_event;

    ConfigParser config;

    int tick=0;

    void setup();

    bool Step(float deltaTime, int interTick);
    void configureVoronoi();
};

#endif // MAINLOOP_HPP
