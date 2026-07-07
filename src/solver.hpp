#ifndef SOLVER_HPP
#define SOLVER_HPP

//#define GLEW_STATIC
//#include <GL/glew.h>
#include "Constants.hpp"
#include "iostream"
#include "support/shaderutils.hpp"
#include "graphmodule.hpp"

class Solver
{
public:
   Solver();

   struct DataProcessor_
   {
      struct Voronoi_ {
           GLuint vao;     /*  VAO with bound cone and offsets */
            GLuint pts;     /*  VBO containing point locations  */
            GLuint pts_back; /*  Double buffer VBO for feedback  */
           GLuint prog;    /*  Shader program (compiled)       */
           GLuint img;     /*  Target image texture            */

           GLuint tex;     /*  RGB texture (bound to fbo)          */
           GLuint depth;   /*  Depth texture (bound to fbo)        */
           GLuint fbo;     /*  Framebuffer for render-to-texture   */

           GLuint renderTexture;

       } voronoi;

      struct Sum_
      {
          GLuint prog;
          GLuint fbo;
          GLuint tex;
          GLuint vao;
      } sum;

      struct Feedback_
      {
          GLuint vao;
          GLuint prog;
      } feedback;

      struct Stipples_
      {
          GLuint vao;
          GLuint prog;
      } stipples;

      struct RenderScreen_
      {
          GLuint framebuffer;
          GLuint textureColorbuffer;
          GLuint rbo;
      } renderscreenStipples;

      RenderScreen_ renderscreenQuad;


   } dataProcessor;

   ShaderUtils shaderutils;

   uint width;
   uint height;

   uint resolution=resolution_init;
   uint samples= samples_init;

   float sx;
   float sy;

   float radius=0.0065f;

   GLuint quad_vao;
   GLuint blit_program;

    void check_shader(GLuint shader);
    GLuint shader_compile(GLenum type, const GLchar *src);
    void program_check(GLuint program);
    GLuint program_link(GLuint vert, GLuint frag);

    void cleanup();
    void voronoi_new(GraphModule &graphModule);
    void fbo_check(const char *description);
    void teardown(GLint *viewport);
   void voronoi_cone_bind(uint16_t n);
   GLuint voronoi_instances(GraphModule &graphModule, int samples);
    void voronoi_draw(GraphModule &graphModule);
    void set_aspect_ratio();

    GLuint quad_new();
    void sum_new(GraphModule &graphModule);
    void sum_draw(GraphModule &graphModule);
    void feedback_new(GraphModule &graphModule);
    GLuint feedback_indices(uint16_t samples, GLuint pts_vbo);
    void feedback_draw(GraphModule &graphModule);

    void stipples_new(GraphModule &graphModule);
    void stipples_draw(GraphModule &graphModule);
   void add_setup(GraphModule &graphModule);
   void draw_quad(GraphModule &graphModule);
};

#endif // SOLVER_HPP
