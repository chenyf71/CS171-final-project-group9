#pragma once

#include <glad/glad.h>

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "Shader.h"
#include "Texture.h"

class Model {
public:
  Model();
  ~Model();

  // load OBJ, return true if ok
  bool loadFromFile(const std::string &path);

  void loadTexture(const std::string &path);

  void draw(Shader &shader);

  glm::mat4 getModelMatrix() const;

  // scale and transform helpers
  void setScale(float s) { scale = s; }
  float getScale() const { return scale; }
  glm::vec3 position{0.0f};
  glm::vec3 rotation{0.0f};

  struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoords;
  };
  const std::vector<Vertex> &getVertices() const { return vertices; }
  const std::vector<unsigned int> &getIndices() const { return indices; }

private:
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;

  Texture *diffuseTexture = nullptr;

  unsigned int VAO = 0, VBO = 0, EBO = 0;
  size_t indexCount = 0;
  float scale       = 1.0f;
};
