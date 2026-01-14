#include "Environment.h"

#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

bool segmentTriangleIntersection(const glm::vec3 &a, const glm::vec3 &b,
    const glm::vec3 &v0, const glm::vec3 &v1, const glm::vec3 &v2,
    glm::vec3 &out_ip, glm::vec3 &out_normal) {
  const float EPS = 1e-12f;

  glm::vec3 dir = b - a;  // 线段方向（未归一化）
  float t_min   = 0.0f;
  float t_max   = 1.0f;  // 用参数 t ∈ [0,1] 表示线段

  glm::vec3 s  = a - v0;
  glm::vec3 e1 = v1 - v0;
  glm::vec3 e2 = v2 - v0;

  glm::vec3 area_v = glm::cross(e1, e2);
  if (glm::dot(area_v, area_v) < EPS) return false;  // 退化三角形

  glm::vec3 s1 = glm::cross(dir, e2);
  glm::vec3 s2 = glm::cross(s, e1);

  float factor = glm::dot(s1, e1);
  if (glm::abs(factor) < EPS) return false;  // 与三角形平面平行或数值不稳定

  float inv_factor = 1.0f / factor;

  float t = glm::dot(s2, e2) * inv_factor;
  float u = glm::dot(s1, s) * inv_factor;
  float v = glm::dot(s2, dir) * inv_factor;

  if (u < 0.0f || v < 0.0f || u + v > 1.0f || t < t_min || t > t_max)
    return false;

  // 交点
  out_ip = a + t * dir;

  // 法线（右手系，v0,v1,v2）
  out_normal = glm::normalize(area_v);

  return true;
}

namespace Environment {

static std::vector<const Model *> g_obstacles;
static std::vector<ShallowRegion> g_shallows;

void addObstacle(const Model *o) { g_obstacles.push_back(o); }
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

  const glm::vec3 segDir = p1 - p0;
  const float segLen2    = glm::dot(segDir, segDir);
  float bestT            = 1.0f + 1e-6f;  // 超过线段末端，作为初始最大值

  glm::vec3 best_ip3(0.0f);
  glm::vec3 best_n3(0.0f);

  for (const auto *obs : g_obstacles) {
    const auto &verts = obs->getVertices();
    const auto &inds  = obs->getIndices();
    if (verts.empty() || inds.size() < 3) continue;

    const glm::mat4 M = obs->getModelMatrix();

    // 逐三角形测试
    const size_t triCount = inds.size() / 3;
    for (size_t ti = 0; ti < triCount; ++ti) {
      unsigned int i0 = inds[ti * 3 + 0];
      unsigned int i1 = inds[ti * 3 + 1];
      unsigned int i2 = inds[ti * 3 + 2];
      if (i0 >= verts.size() || i1 >= verts.size() || i2 >= verts.size())
        continue;

      glm::vec3 v0w = glm::vec3(M * glm::vec4(verts[i0].position, 1.0f));
      glm::vec3 v1w = glm::vec3(M * glm::vec4(verts[i1].position, 1.0f));
      glm::vec3 v2w = glm::vec3(M * glm::vec4(verts[i2].position, 1.0f));

      glm::vec3 ip3, n3;
      if (segmentTriangleIntersection(p0, p1, v0w, v1w, v2w, ip3, n3)) {
        // 计算参数 t，选择距离 p0 最近的交点
        float t = 0.0f;
        if (segLen2 > 0.0f)
          t = glm::dot(ip3 - p0, segDir) / segLen2;
        else
          t = 0.0f;

        if (t >= 0.0f && t <= 1.0f && t < bestT) {
          // 投影法线到 XZ 平面（水平法线），避免 y 分量影响 2D 碰撞响应
          glm::vec2 n2(n3.x, n3.z);
          float n2len = glm::length(n2);
          if (n2len < 1e-8f) {
            // 法线几乎垂直于 XZ 平面，跳过该交点（通常为水平面，不影响2D导航）
            continue;
          }

          bestT    = t;
          best_ip3 = ip3;
          best_n3  = n3;
          hit      = true;
        }
      }
    }
  }

  if (hit) {
    out_ip = glm::vec2(best_ip3.x, best_ip3.z);
    glm::vec2 n2(best_n3.x, best_n3.z);
    out_normal = glm::normalize(n2);
  }

  return hit;
}

}  // namespace Environment
