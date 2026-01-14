#include "Environment.h"

#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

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
  bool hit = false;
  const glm::vec3 p0(a.x, 0.0f, a.y);
  const glm::vec3 p1(b.x, 0.0f, b.y);
  // TODO: 你需要实现这个函数，检测线段 p0-p1 是否与任意障碍物模型相交
  // 如果相交，设置 out_ip 为世界坐标系下的交点位置，out_normal
  // 为世界坐标系下的交点处的法线方向，然后返回 true；否则返回 false

  return hit;
}

}  // namespace Environment
