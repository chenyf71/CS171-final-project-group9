#pragma once

#include <glad/glad.h>

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "Shader.h"

class Model {
public:
  Model();
  ~Model();

  // load OBJ, return true if ok
  bool loadFromFile(const std::string &path);

  void draw(Shader &shader, const glm::mat4 &model);

  // scale and transform helpers
  void setScale(float s) { scale = s; }
  glm::vec3 position{0.0f};
  glm::vec3 rotation{0.0f};

private:
  unsigned int VAO = 0, VBO = 0, EBO = 0;
  size_t indexCount = 0;
  float scale       = 1.0f;
};
