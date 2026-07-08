cmake_minimum_required(VERSION 3.14)

set(GLM_DIR    ${CMAKE_SOURCE_DIR}/external/glm-0.9.9.8)
set(IMGUI_ROOT ${CMAKE_SOURCE_DIR}/external/imgui-1.85)

# SDL2, glew, glm, ImGui
add_subdirectory("external")
set(EXECUTABLE_NAME "SwingLine")

#set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_CXX_STANDARD 17)

project(${EXECUTABLE_NAME}
    VERSION     0.15
    DESCRIPTION "SDL2 OpenGL Marching Cubes Boids "
    LANGUAGES CXX
)

# IMGUI
set(IMGUI_SOURCES ${IMGUI_ROOT}/imgui.cpp ${IMGUI_ROOT}/imgui_draw.cpp ${IMGUI_ROOT}/imgui_widgets.cpp ${IMGUI_ROOT}/imgui_tables.cpp)
set(IMGUI_IMPL_SOURCES ${IMGUI_ROOT}/backends/imgui_impl_sdl.cpp ${IMGUI_ROOT}/backends/imgui_impl_opengl3.cpp)


SET(TARGET_H

    src/Constants.hpp
    src/structs.hpp

    src/graphmodule.hpp
    src/mainloop.hpp
    src/solver.hpp

    src/support/shaderutils.hpp
    src/support/arcball_camera.hpp
    src/support/Buffer.h
    src/support/ComputeProcess.h
    src/support/ConfigParser.h
    src/support/Icosphere.h
    src/support/NoiseSettings.h
    src/support/DistributedNoise.hpp
)

SET(TARGET_SRC

    src/graphmodule.cpp
    src/mainloop.cpp
    src/solver.cpp

    src/support/shaderutils.cpp
    src/support/Buffer.cpp
    src/support/ComputeProcess.cpp
    src/support/ConfigParser.cpp
    src/support/Icosphere.cpp
    src/support/NoiseSettings.cpp
    src/support/DistributedNoise.cpp


    src/main.cpp
)


add_executable(${EXECUTABLE_NAME} ${TARGET_SRC} ${TARGET_H}
                       ${IMGUI_SOURCES} ${IMGUI_IMPL_SOURCES})

target_include_directories(${EXECUTABLE_NAME} PUBLIC "${IMGUI_ROOT}")
target_include_directories(${EXECUTABLE_NAME} PUBLIC "${IMGUI_ROOT}/backends")

set(homeDir "/home/geotyper")

set(stb_lib  ${homeDir}/CPP_lib/stb)
include_directories(${stb_lib})

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -I${CMAKE_CUDA_TOOLKIT_INCLUDE_DIRECTORIES}")
target_include_directories(${EXECUTABLE_NAME} PUBLIC "${GLM_DIR}")

# Windows prereq: get dev libraries from https://www.libsdl.org/download-2.0.php
find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})
# workaround for CMP0004 issue with the SDL2 libraries on Linux
string(STRIP "${SDL2_LIBRARIES}" SDL2_LIBRARIES)
target_link_libraries(${EXECUTABLE_NAME} ${SDL2_LIBRARIES})

# OpenGL
set(OpenGL_GL_PREFERENCE "GLVND")
find_package(OpenGL REQUIRED COMPONENTS OpenGL)
if(NOT TARGET OpenGL::OpenGL)
  target_link_libraries(${EXECUTABLE_NAME} OpenGL::GL)
  target_include_directories(${EXECUTABLE_NAME} PUBLIC OpenGL::GL)
else()
  target_link_libraries(${EXECUTABLE_NAME} OpenGL::OpenGL)
  target_include_directories(${EXECUTABLE_NAME} PUBLIC OpenGL::OpenGL)
endif()

# GL Extension Wrangler (GLEW) get dev libraries from http://glew.sourceforge.net/
find_package(GLEW REQUIRED)
target_link_libraries(${EXECUTABLE_NAME} "${GLEW_LIBRARIES}" -ldl -lpthread )
target_include_directories(${EXECUTABLE_NAME} PUBLIC "${GLEW_INCLUDE_DIRS}")


