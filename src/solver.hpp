#ifndef SOLVER_HPP
#define SOLVER_HPP

//#define GLEW_STATIC
//#include <GL/glew.h>
#include "Constants.hpp"
#include "iostream"
#include "support/shaderutils.hpp"
#include "graphmodule.hpp"
#include "support/DistributedNoise.hpp"
#include <glm/gtc/matrix_transform.hpp>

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

   // Distributed Noise & Wang Tiling
   GLuint dist_points_vao = 0;
   GLuint dist_points_vbo = 0;
   GLsizei dist_points_count = 0;

   // Two-pass stippling VBO/VAO
   GLuint stipples_two_pass_vao = 0;
   GLuint stipples_two_pass_vbo = 0;

   GLuint dist_grid_vao = 0;
   GLuint dist_grid_vbo = 0;
   GLsizei dist_grid_vertices = 0;

   GLuint dist_seams_vao = 0;
   GLuint dist_seams_vbo = 0;
   GLsizei dist_seams_vertices = 0;

   std::vector<DistributedNoise::WangTile> wang_tiles;
   std::vector<DistributedNoise::Point> base_tile_unmerged;
   std::vector<DistributedNoise::SeamLine> grid_seams;
   std::vector<glm::vec3> distributed_points;
   
   int current_grid_size = 0;
   int current_tiling_mode = -1;
   bool current_show_single_tile = false;
   bool current_show_seams = false;
   float current_density_scale = 0.0f;
   bool current_local_repulsion = false;
   float current_repulsion_radius = 0.0f;
   float current_repulsion_force = 0.0f;
   int current_repulsion_iterations = 0;
   bool current_trace_seams_with_points = false;
   float current_seam_point_size = 0.0f;
   float current_seam_point_spacing = 0.0f;
   GLuint current_texture_id = 0;
   bool current_dark_background = false;

   std::vector<float> stipple_angles;
   void check_stipple_angles(size_t size);

   void precompute_distributed_noise(float r_base, float r_edge);
   void update_distributed_noise(GraphModule &graphModule, int grid_size, int tiling_mode, bool show_single_tile, bool show_seams);
   void distributed_draw(GraphModule &graphModule);
   void cleanup_distributed();
};

#endif // SOLVER_HPP
