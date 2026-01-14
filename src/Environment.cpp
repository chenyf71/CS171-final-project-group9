#include "Environment.h"
#include <algorithm>

namespace Environment {

static std::vector<Obstacle> g_obstacles;
static std::vector<ShallowRegion> g_shallows;

void addObstacle(const Obstacle &o) { g_obstacles.push_back(o); }
void addShallowRegion(const ShallowRegion &r) { g_shallows.push_back(r); }
void clear() {
  g_obstacles.clear();
  g_shallows.clear();
}

float getDepthAt(const glm::vec2 &pos) {
  // Default deep water depth
  float depth = 10.0f;
  // if inside any shallow region, return its depth (closest match)
  for (const auto &r : g_shallows) {
    if (pos.x >= r.min.x && pos.x <= r.max.x && pos.y >= r.min.y && pos.y <= r.max.y) {
      depth = std::min(depth, r.depth);
    }
  }
  return depth;
}

bool segmentIntersectsObstacle(const glm::vec2 &a, const glm::vec2 &b, glm::vec2 &out_ip, glm::vec2 &out_normal) {
  // check intersection with circles (obstacles)
  for (const auto &o : g_obstacles) {
    // Project segment onto circle center
    glm::vec2 d = b - a;
    glm::vec2 f = a - o.center;
    float A = glm::dot(d, d);
    float B = 2.0f * glm::dot(f, d);
    float C = glm::dot(f, f) - o.radius * o.radius;
    float discr = B * B - 4 * A * C;
    if (discr < 0.0f) continue; // no intersection
    discr = sqrt(discr);
    float t1 = (-B - discr) / (2.0f * A);
    float t2 = (-B + discr) / (2.0f * A);
    float t = 1e9f;
    if (t1 >= 0.0f && t1 <= 1.0f) t = t1;
    else if (t2 >= 0.0f && t2 <= 1.0f) t = t2;
    if (t <= 1.0f) {
      out_ip = a + d * t;
      glm::vec2 normal = glm::normalize(out_ip - o.center);
      out_normal = normal;
      return true;
    }
  }
  return false;
}

} // namespace Environment
