#include "Environment.h"

#include <algorithm>

namespace Environment {

static std::vector<Model> g_obstacles;
static std::vector<ShallowRegion> g_shallows;

void addObstacle(const Model &o) {
  g_obstacles.push_back(o);
}
void addShallowRegion(const ShallowRegion &r) {
  g_shallows.push_back(r);
}
void clear() {
  g_obstacles.clear();
  g_shallows.clear();
}

float getDepthAt(const glm::vec2 &pos) {
  // Water level is at y=0
  // Seabed is at y = 0.1x - 4
  // Depth = WaterLevel - Seabed = 0 - (0.1x - 4) = 4 - 0.1x
  float d = 4.0f - 0.1f * pos.x;
  return (d > 0.0001f) ? d : 0.0001f;  // Clamp to avoid non-positive depth
}

bool segmentIntersectsObstacle(const glm::vec2 &a, const glm::vec2 &b,
    glm::vec2 &out_ip, glm::vec2 &out_normal) {
  return false;  // TODO
}

}  // namespace Environment
