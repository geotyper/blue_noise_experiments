#ifndef DISTRIBUTED_NOISE_HPP
#define DISTRIBUTED_NOISE_HPP

#pragma once

#include <vector>
#include <cmath>
#include <random>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <iostream>
#include "glm/vec3.hpp"
#include "glm/vec2.hpp"

namespace DistributedNoise {

struct Point {
    float x, y;
    int id; // 0 = T (tile base), 1 = E (edge)
    float rank;
};

struct Triangle {
    int p1, p2, p3; // indices in points vector
    glm::vec2 c;    // circumcenter
    float r2;       // circumradius squared
    bool bad;
};

// Edge for Delaunay triangulation
struct Edge {
    int p1, p2;
    bool operator==(const Edge& other) const {
        return (p1 == other.p1 && p2 == other.p2) || (p1 == other.p2 && p2 == other.p1);
    }
};

struct SeamLine {
    std::vector<glm::vec2> vertices;
};

struct WangTile {
    std::vector<glm::vec3> points; // final points inside [0, 1] x [0, 1]
    SeamLine seams[4];             // North=0, East=1, South=2, West=3
};

// Bridson's O(N) Poisson Disk Sampling
std::vector<Point> poisson_disk_sample(float r, int max_attempts = 30);

// Delaunay Triangulation using Bowyer-Watson algorithm
std::vector<Triangle> delaunay_triangulate(std::vector<Point>& points);

// Dijkstra shortest path on Voronoi graph to build the seam
// Returns list of triangle circumcenters forming the seam
std::vector<glm::vec2> find_seam_path(const std::vector<Point>& points, 
                                      const std::vector<Triangle>& triangles, 
                                      int edge_dir,
                                      float r);

// Merge base tile and edge tile along one direction
// edge_dir: 0 = North, 1 = East, 2 = South, 3 = West
std::vector<Point> merge_tile_boundary(const std::vector<Point>& T, 
                                       const std::vector<Point>& E, 
                                       int edge_dir,
                                       SeamLine& out_seam,
                                       float r);

// Precomputes the 16 Wang tiles from base and edge distributions
// edge_colors: 2 possible colors (0 and 1) for each edge
std::vector<WangTile> precompute_wang_tiles(float r_base, float r_edge);

// Tiles a grid of size grid_w x grid_h using the 16 Wang tiles
// Returns a combined list of points in [0, grid_w] x [0, grid_h]
// Also returns all grid-space seam lines for visualization
std::vector<glm::vec3> tile_grid(const std::vector<WangTile>& tiles, 
                                 int grid_w, 
                                 int grid_h, 
                                 bool merged, 
                                 std::vector<SeamLine>& out_grid_seams,
                                 const std::vector<Point>& base_tile_unmerged,
                                 const unsigned char* img_data,
                                 int img_w,
                                 int img_h,
                                 bool dark_background,
                                 float density_scale);

} // namespace DistributedNoise

#endif // DISTRIBUTED_NOISE_HPP
