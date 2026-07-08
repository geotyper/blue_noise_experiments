#include "DistributedNoise.hpp"
#include <chrono>
#include <random>

namespace DistributedNoise {

// Custom hash for std::pair<int, int> to use in unordered_map
struct PairHash {
    template <class T1, class T2>
    std::size_t operator()(const std::pair<T1, T2>& p) const {
        auto h1 = std::hash<T1>{}(p.first);
        auto h2 = std::hash<T2>{}(p.second);
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

// Helper for distance calculation
inline float dist(const Point& a, const Point& b) {
    return std::sqrt((a.x - b.x)*(a.x - b.x) + (a.y - b.y)*(a.y - b.y));
}

inline float dist2d(const glm::vec2& a, const glm::vec2& b) {
    return std::sqrt((a.x - b.x)*(a.x - b.x) + (a.y - b.y)*(a.y - b.y));
}

// Point-in-polygon ray-casting test
bool point_in_polygon(glm::vec2 p, const std::vector<glm::vec2>& polygon) {
    bool inside = false;
    int n = polygon.size();
    if (n < 3) return false;
    for (int i = 0, j = n - 1; i < n; j = i++) {
        if (((polygon[i].y > p.y) != (polygon[j].y > p.y)) &&
            (p.x < (polygon[j].x - polygon[i].x) * (p.y - polygon[i].y) / (polygon[j].y - polygon[i].y) + polygon[i].x)) {
            inside = !inside;
        }
    }
    return inside;
}

std::vector<Point> poisson_disk_sample(float r, int max_attempts) {
    std::vector<Point> points;
    float cell_size = r / std::sqrt(2.0f);
    int grid_width = std::ceil(1.0f / cell_size);
    int grid_height = std::ceil(1.0f / cell_size);
    std::vector<std::vector<int>> grid(grid_width, std::vector<int>(grid_height, -1));

    std::vector<Point> active_list;
    std::random_device rd;
    unsigned int seed = rd();
    if (seed == 0) {
        seed = std::chrono::system_clock::now().time_since_epoch().count();
    }
    std::mt19937 gen(seed);
    std::uniform_real_distribution<float> dis(0.0f, 1.0f);

    // Insert first point
    Point p0 = {dis(gen), dis(gen), 0, 0.0f};
    points.push_back(p0);
    active_list.push_back(p0);
    grid[std::clamp(int(p0.x / cell_size), 0, grid_width - 1)][std::clamp(int(p0.y / cell_size), 0, grid_height - 1)] = 0;

    while (!active_list.empty()) {
        std::uniform_int_distribution<int> index_dis(0, active_list.size() - 1);
        int idx = index_dis(gen);
        Point p = active_list[idx];

        bool found = false;
        for (int attempt = 0; attempt < max_attempts; ++attempt) {
            std::uniform_real_distribution<float> angle_dis(0.0f, 2.0f * M_PI);
            std::uniform_real_distribution<float> radius_dis(r, 2.0f * r);
            float theta = angle_dis(gen);
            float radius = radius_dis(gen);
            Point new_p = {p.x + radius * std::cos(theta), p.y + radius * std::sin(theta), 0, 0.0f};

            if (new_p.x >= 0.0f && new_p.x <= 1.0f && new_p.y >= 0.0f && new_p.y <= 1.0f) {
                int gx = std::clamp(int(new_p.x / cell_size), 0, grid_width - 1);
                int gy = std::clamp(int(new_p.y / cell_size), 0, grid_height - 1);

                bool too_close = false;
                for (int dx = -2; dx <= 2; ++dx) {
                    for (int dy = -2; dy <= 2; ++dy) {
                        int nx = gx + dx;
                        int ny = gy + dy;
                        if (nx >= 0 && nx < grid_width && ny >= 0 && ny < grid_height) {
                            int p_idx = grid[nx][ny];
                            if (p_idx != -1) {
                                float dist2 = (new_p.x - points[p_idx].x)*(new_p.x - points[p_idx].x) + 
                                              (new_p.y - points[p_idx].y)*(new_p.y - points[p_idx].y);
                                if (dist2 < r * r) {
                                    too_close = true;
                                    break;
                                }
                              }
                          }
                      }
                      if (too_close) break;
                  }

                  if (!too_close) {
                      points.push_back(new_p);
                      active_list.push_back(new_p);
                      grid[gx][gy] = points.size() - 1;
                      found = true;
                      break;
                  }
              }
          }

          if (!found) {
              active_list.erase(active_list.begin() + idx);
          }
      }

      std::shuffle(points.begin(), points.end(), gen);
      for (size_t i = 0; i < points.size(); ++i) {
          points[i].rank = (float)i / points.size();
      }
      return points;
}

std::vector<Triangle> delaunay_triangulate(std::vector<Point>& points) {
    int n = points.size();
    std::vector<Point> pts = points;
    
    // Add super-triangle vertices
    pts.push_back({-10.0f, -10.0f, -1, 0.0f});
    pts.push_back({10.0f, -10.0f, -2, 0.0f});
    pts.push_back({0.0f, 10.0f, -3, 0.0f});

    std::vector<Triangle> triangles;
    auto make_triangle = [&](int p1, int p2, int p3) {
        Triangle t;
        t.p1 = p1; t.p2 = p2; t.p3 = p3;
        t.bad = false;
        
        float ax = pts[p1].x, ay = pts[p1].y;
        float bx = pts[p2].x, by = pts[p2].y;
        float cx = pts[p3].x, cy = pts[p3].y;
        
        float d = 2.0f * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by));
        if (std::abs(d) < 1e-9f) {
            t.c = {0.0f, 0.0f};
            t.r2 = 1e9f;
        } else {
            float ux = ((ax*ax + ay*ay)*(by - cy) + (bx*bx + by*by)*(cy - ay) + (cx*cx + cy*cy)*(ay - by)) / d;
            float uy = ((ax*ax + ay*ay)*(cx - bx) + (bx*bx + by*by)*(ax - cx) + (cx*cx + cy*cy)*(bx - ax)) / d;
            t.c = {ux, uy};
            t.r2 = (ax - ux)*(ax - ux) + (ay - uy)*(ay - uy);
        }
        return t;
    };

    triangles.push_back(make_triangle(n, n+1, n+2));

    for (int i = 0; i < n; ++i) {
        std::vector<Triangle> bad_triangles;
        std::vector<Triangle> good_triangles;
        
        for (const auto& t : triangles) {
            float dx = pts[i].x - t.c.x;
            float dy = pts[i].y - t.c.y;
            if (dx*dx + dy*dy < t.r2 - 1e-5f) {
                bad_triangles.push_back(t);
            } else {
                good_triangles.push_back(t);
            }
        }
        
        std::unordered_map<std::pair<int, int>, int, PairHash> edge_counts;
        for (const auto& t : bad_triangles) {
            auto add_edge = [&](int a, int b) {
                int u = std::min(a, b);
                int v = std::max(a, b);
                edge_counts[{u, v}]++;
            };
            add_edge(t.p1, t.p2);
            add_edge(t.p2, t.p3);
            add_edge(t.p3, t.p1);
        }
        
        triangles = good_triangles;
        for (const auto& edge : edge_counts) {
            if (edge.second == 1) {
                triangles.push_back(make_triangle(edge.first.first, edge.first.second, i));
            }
        }
    }

    // Remove triangles sharing vertices with super-triangle
    triangles.erase(std::remove_if(triangles.begin(), triangles.end(), [&](const Triangle& t) {
        return t.p1 >= n || t.p2 >= n || t.p3 >= n;
    }), triangles.end());

    return triangles;
}

struct DijkstraNode {
    int id;
    float dist;
    bool operator>(const DijkstraNode& other) const {
        return dist > other.dist;
    }
};

std::vector<glm::vec2> find_seam_path(const std::vector<Point>& points, 
                                      const std::vector<Triangle>& triangles, 
                                      int edge_dir,
                                      float r) {
    int M = triangles.size();
    int StartNode = M;
    int EndNode = M + 1;
    
    // Find d_max for Delaunay edges
    float d_max = 0.0f;
    for (const auto& t : triangles) {
        auto check_edge = [&](int p1, int p2) {
            float d = dist(points[p1], points[p2]);
            if (d > d_max) d_max = d;
        };
        check_edge(t.p1, t.p2);
        check_edge(t.p2, t.p3);
        check_edge(t.p3, t.p1);
    }
    if (d_max < 1e-4f) d_max = 0.1f; // fallback

    // Map Delaunay edges to the triangles that share them
    std::unordered_map<std::pair<int, int>, std::vector<int>, PairHash> edge_to_triangles;
    for (int i = 0; i < M; ++i) {
        auto add_edge = [&](int a, int b) {
            int u = std::min(a, b);
            int v = std::max(a, b);
            edge_to_triangles[{u, v}].push_back(i);
        };
        add_edge(triangles[i].p1, triangles[i].p2);
        add_edge(triangles[i].p2, triangles[i].p3);
        add_edge(triangles[i].p3, triangles[i].p1);
    }

    struct GraphEdge {
        int to;
        float weight;
    };
    std::vector<std::vector<GraphEdge>> adj(M + 2);

    // Build the graph transitions between adjacent triangles
    for (const auto& pair : edge_to_triangles) {
        int p1 = pair.first.first;
        int p2 = pair.first.second;
        const auto& tris = pair.second;
        
        float d = dist(points[p1], points[p2]);
        // Penalty function: c = (1 - d/d_max)^10
        float w = std::pow(1.0f - std::min(d / d_max, 1.0f), 10.0f);
        
        if (tris.size() == 2) {
            adj[tris[0]].push_back({tris[1], w});
            adj[tris[1]].push_back({tris[0], w});
        }
    }

    // Connect virtual Start and End nodes to boundaries based on edge direction
    // North=0, East=1, South=2, West=3
    float edge_margin = r * 1.5f;
    for (int i = 0; i < M; ++i) {
        const auto& t = triangles[i];
        bool is_start = false;
        bool is_end = false;
        
        float ax = points[t.p1].x, ay = points[t.p1].y;
        float bx = points[t.p2].x, by = points[t.p2].y;
        float cx = points[t.p3].x, cy = points[t.p3].y;
        
        if (edge_dir == 0) { // North (left to right, seam along top boundary y=1)
            is_start = (ax < edge_margin || bx < edge_margin || cx < edge_margin);
            is_end   = (ax > 1.0f - edge_margin || bx > 1.0f - edge_margin || cx > 1.0f - edge_margin);
        } else if (edge_dir == 1) { // East (top to bottom, seam along right boundary x=1)
            is_start = (ay > 1.0f - edge_margin || by > 1.0f - edge_margin || cy > 1.0f - edge_margin);
            is_end   = (ay < edge_margin || by < edge_margin || cy < edge_margin);
        } else if (edge_dir == 2) { // South (right to left, seam along bottom boundary y=0)
            is_start = (ax > 1.0f - edge_margin || bx > 1.0f - edge_margin || cx > 1.0f - edge_margin);
            is_end   = (ax < edge_margin || bx < edge_margin || cx < edge_margin);
        } else if (edge_dir == 3) { // West (bottom to top, seam along left boundary x=0)
            is_start = (ay < edge_margin || by < edge_margin || cy < edge_margin);
            is_end   = (ay > 1.0f - edge_margin || by > 1.0f - edge_margin || cy > 1.0f - edge_margin);
        }

        if (is_start) {
            adj[StartNode].push_back({i, 0.0f});
            adj[i].push_back({StartNode, 0.0f});
        }
        if (is_end) {
            adj[i].push_back({EndNode, 0.0f});
            adj[EndNode].push_back({i, 0.0f});
        }
    }

    // Run Dijkstra
    std::vector<float> min_dist(M + 2, 1e9f);
    std::vector<int> parent(M + 2, -1);
    std::priority_queue<DijkstraNode, std::vector<DijkstraNode>, std::greater<DijkstraNode>> pq;

    min_dist[StartNode] = 0.0f;
    pq.push({StartNode, 0.0f});

    while (!pq.empty()) {
        auto curr = pq.top();
        pq.pop();
        int u = curr.id;
        if (curr.dist > min_dist[u]) continue;
        if (u == EndNode) break;
        
        for (const auto& edge : adj[u]) {
            int v = edge.to;
            float w = edge.weight;
            if (min_dist[u] + w < min_dist[v]) {
                min_dist[v] = min_dist[u] + w;
                parent[v] = u;
                pq.push({v, min_dist[v]});
            }
        }
    }

    std::vector<glm::vec2> seam_vertices;
    if (min_dist[EndNode] < 1e8f) {
        // Path found! Reconstruct using stable centroids of the triangles
        int curr = parent[EndNode];
        while (curr != StartNode && curr != -1) {
            const auto& t = triangles[curr];
            glm::vec2 centroid = (glm::vec2(points[t.p1].x, points[t.p1].y) + 
                                  glm::vec2(points[t.p2].x, points[t.p2].y) + 
                                  glm::vec2(points[t.p3].x, points[t.p3].y)) / 3.0f;
            seam_vertices.push_back(centroid);
            curr = parent[curr];
        }
        // reverse to make it go from Start to End
        std::reverse(seam_vertices.begin(), seam_vertices.end());
    } else {
        // Fallback seam in case of triangulation/Dijkstra boundary issue
        std::cout << "Warning: Dijkstra failed to find seam. Using fallback straight seam." << std::endl;
        if (edge_dir == 0) { // North
            seam_vertices = { {0.0f, 0.7f}, {1.0f, 0.7f} };
        } else if (edge_dir == 1) { // East
            seam_vertices = { {0.7f, 1.0f}, {0.7f, 0.0f} };
        } else if (edge_dir == 2) { // South
            seam_vertices = { {1.0f, 0.3f}, {0.0f, 0.3f} };
        } else { // West
            seam_vertices = { {0.3f, 0.0f}, {0.3f, 1.0f} };
        }
    }
    return seam_vertices;
}

std::vector<Point> merge_tile_boundary(const std::vector<Point>& T, 
                                       const std::vector<Point>& E, 
                                       int edge_dir,
                                       SeamLine& out_seam,
                                       float r) {
    std::vector<Point> T_kept;
    std::vector<Point> E_kept;
    
    // Filter active regions for overlap
    // North=0, East=1, South=2, West=3
    if (edge_dir == 0) { // North
        for (const auto& p : T) if (p.y < 0.8f) { Point temp = p; temp.id = 0; T_kept.push_back(temp); }
        for (const auto& p : E) if (p.y > 0.6f) { Point temp = p; temp.id = 1; E_kept.push_back(temp); }
    } else if (edge_dir == 1) { // East
        for (const auto& p : T) if (p.x < 0.8f) { Point temp = p; temp.id = 0; T_kept.push_back(temp); }
        for (const auto& p : E) if (p.x > 0.6f) { Point temp = p; temp.id = 1; E_kept.push_back(temp); }
    } else if (edge_dir == 2) { // South
        for (const auto& p : T) if (p.y > 0.2f) { Point temp = p; temp.id = 0; T_kept.push_back(temp); }
        for (const auto& p : E) if (p.y < 0.4f) { Point temp = p; temp.id = 1; E_kept.push_back(temp); }
    } else { // West
        for (const auto& p : T) if (p.x > 0.2f) { Point temp = p; temp.id = 0; T_kept.push_back(temp); }
        for (const auto& p : E) if (p.x < 0.4f) { Point temp = p; temp.id = 1; E_kept.push_back(temp); }
    }

    std::vector<Point> P = T_kept;
    P.insert(P.end(), E_kept.begin(), E_kept.end());

    if (P.size() < 3) return T; // Safe fallback

    // Triangulate overlap
    std::vector<Triangle> triangles = delaunay_triangulate(P);

    // Find Dijkstra seam path
    std::vector<glm::vec2> seam_path = find_seam_path(P, triangles, edge_dir, r);
    out_seam.vertices = seam_path;

    // Create polygon to check which points to keep from E vs T
    std::vector<glm::vec2> polygon = seam_path;
    if (edge_dir == 0) { // North
        polygon.push_back({1.0f, 1.0f});
        polygon.push_back({0.0f, 1.0f});
    } else if (edge_dir == 1) { // East
        polygon.push_back({1.0f, 0.0f});
        polygon.push_back({1.0f, 1.0f});
    } else if (edge_dir == 2) { // South
        polygon.push_back({0.0f, 0.0f});
        polygon.push_back({1.0f, 0.0f});
    } else { // West
        polygon.push_back({0.0f, 1.0f});
        polygon.push_back({0.0f, 0.0f});
    }

    std::vector<Point> merged_points;
    // Add points that are not in the overlap regions first
    if (edge_dir == 0) { // North
        for (const auto& p : T) if (p.y < 0.6f) merged_points.push_back(p);
    } else if (edge_dir == 1) { // East
        for (const auto& p : T) if (p.x < 0.6f) merged_points.push_back(p);
    } else if (edge_dir == 2) { // South
        for (const auto& p : T) if (p.y > 0.4f) merged_points.push_back(p);
    } else { // West
        for (const auto& p : T) if (p.x > 0.4f) merged_points.push_back(p);
    }

    // Classify overlap points
    for (const auto& p : P) {
        glm::vec2 pos(p.x, p.y);
        bool in_poly = point_in_polygon(pos, polygon);
        if (p.id == 0 && !in_poly) {
            merged_points.push_back(p);
        } else if (p.id == 1 && in_poly) {
            merged_points.push_back(p);
        }
    }
    return merged_points;
}

std::vector<WangTile> precompute_wang_tiles(float r_base, float r_edge) {
    std::cout << "Precomputing Wang Tiles..." << std::endl;
    // 16 base distributions
    std::vector<std::vector<Point>> T_set(16);
    for (int i = 0; i < 16; ++i) {
        T_set[i] = poisson_disk_sample(r_base);
    }
    
    // 2 edge distributions
    std::vector<std::vector<Point>> E_set(2);
    E_set[0] = poisson_disk_sample(r_edge);
    E_set[1] = poisson_disk_sample(r_edge);

    std::vector<WangTile> tiles(16);

    for (int i = 0; i < 16; ++i) {
        // North color = (i >> 3) & 1
        // East color  = (i >> 2) & 1
        // South color = (i >> 1) & 1
        // West color  = i & 1
        int cN = (i >> 3) & 1;
        int cE = (i >> 2) & 1;
        int cS = (i >> 1) & 1;
        int cW = i & 1;

        std::vector<Point> P = T_set[i];
        
        P = merge_tile_boundary(P, E_set[cN], 0, tiles[i].seams[0], r_edge); // North
        P = merge_tile_boundary(P, E_set[cE], 1, tiles[i].seams[1], r_edge); // East
        P = merge_tile_boundary(P, E_set[cS], 2, tiles[i].seams[2], r_edge); // South
        P = merge_tile_boundary(P, E_set[cW], 3, tiles[i].seams[3], r_edge); // West

        // Convert final Point vector to glm::vec3 format for GPU rendering
        for (const auto& p : P) {
            tiles[i].points.push_back(glm::vec3(p.x, p.y, p.rank));
        }
    }
    std::cout << "Wang Tiles Precomputed Successfully!" << std::endl;
    return tiles;
}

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
                                 float density_scale) {
    std::vector<glm::vec3> total_points;
    out_grid_seams.clear();

    if (tiles.size() < 16) return total_points;

    // Scanline algorithm to select tiles
    std::vector<std::vector<int>> grid_colors_N(grid_w, std::vector<int>(grid_h, 0));
    std::vector<std::vector<int>> grid_colors_E(grid_w, std::vector<int>(grid_h, 0));
    std::vector<std::vector<int>> grid_colors_S(grid_w, std::vector<int>(grid_h, 0));
    std::vector<std::vector<int>> grid_colors_W(grid_w, std::vector<int>(grid_h, 0));

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> color_dis(0, 1);

    for (int y = 0; y < grid_h; ++y) {
        for (int x = 0; x < grid_w; ++x) {
            // Assign colors matching neighbors
            int cN = (y == grid_h - 1) ? color_dis(gen) : color_dis(gen);
            int cS = (y == 0) ? color_dis(gen) : grid_colors_N[x][y - 1];
            int cW = (x == 0) ? color_dis(gen) : grid_colors_E[x - 1][y];
            int cE = (x == grid_w - 1) ? color_dis(gen) : color_dis(gen);

            grid_colors_N[x][y] = cN;
            grid_colors_E[x][y] = cE;
            grid_colors_S[x][y] = cS;
            grid_colors_W[x][y] = cW;

            // Find matching tile index
            // North=bit3, East=bit2, South=bit1, West=bit0
            int tile_idx = (cN << 3) | (cE << 2) | (cS << 1) | cW;

            if (merged) {
                const auto& tile = tiles[tile_idx];
                size_t S = tile.points.size();
                for (size_t idx = 0; idx < S; ++idx) {
                    const auto& p = tile.points[idx];
                    
                    float px = (p.x + x) / grid_w;
                    float py = (p.y + y) / grid_h;
                    
                    if (img_data && img_w > 0 && img_h > 0) {
                        int img_x = std::clamp((int)(px * (img_w - 1)), 0, img_w - 1);
                        int img_y = std::clamp((int)((1.0f - py) * (img_h - 1)), 0, img_h - 1);
                        float intensity = img_data[img_y * img_w + img_x] / 255.0f;
                        float D = dark_background ? intensity : (1.0f - intensity);
                        D *= density_scale;
                        float rank = p.z; // rank stored in z coordinate
                        if (rank >= D) continue;
                    }
                    total_points.push_back(glm::vec3(p.x + x, p.y + y, p.z));
                }

                // Collect seam lines in grid space
                for (int dir = 0; dir < 4; ++dir) {
                    SeamLine seam = tile.seams[dir];
                    for (auto& v : seam.vertices) {
                        v.x += x;
                        v.y += y;
                    }
                    out_grid_seams.push_back(seam);
                }
            } else {
                // Unmerged: just put the base tile points
                size_t S = base_tile_unmerged.size();
                for (size_t idx = 0; idx < S; ++idx) {
                    const auto& p = base_tile_unmerged[idx];
                    
                    float px = (p.x + x) / grid_w;
                    float py = (p.y + y) / grid_h;
                    
                    if (img_data && img_w > 0 && img_h > 0) {
                        int img_x = std::clamp((int)(px * (img_w - 1)), 0, img_w - 1);
                        int img_y = std::clamp((int)((1.0f - py) * (img_h - 1)), 0, img_h - 1);
                        float intensity = img_data[img_y * img_w + img_x] / 255.0f;
                        float D = dark_background ? intensity : (1.0f - intensity);
                        D *= density_scale;
                        float rank = p.rank;
                        if (rank >= D) continue;
                    }
                    total_points.push_back(glm::vec3(p.x + x, p.y + y, p.rank));
                }
            }
        }
    }

    return total_points;
}

} // namespace DistributedNoise
