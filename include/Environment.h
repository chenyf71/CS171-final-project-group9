#pragma once
#include <glm/glm.hpp>
#include <vector>

#include "Model.h"
namespace Environment {

struct Obstacle {
  glm::vec2 center;
  float radius;
};

struct ShallowRegion {
  glm::vec2 min;  // inclusive
  glm::vec2 max;  // inclusive
  float depth;    // water depth in this region
};

// registration (store pointer to always use the latest transform)
void addObstacle(const Model *o);
void addShallowRegion(const ShallowRegion &r);  // TODO: REMOVE

// queries
float getDepthAt(const glm::vec2 &pos);  // returns positive depth (meters)

// returns true if segment (a->b) intersects any obstacle; fills intersection
// point and normal
bool segmentIntersectsObstacle(const glm::vec2 &a, const glm::vec2 &b,
    glm::vec2 &out_ip, glm::vec2 &out_normal);

// clear (for tests)
void clear();

}  // namespace Environment
