#pragma once
#include <glad/glad.h>

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "Shader.h"

class Skybox {
public:
  Skybox(const std::vector<std::string> &faces);
  ~Skybox();

  void draw(const glm::mat4 &view, const glm::mat4 &projection);
  unsigned int getTextureID() const { return textureID; }

private:
  unsigned int VAO, VBO;
  unsigned int textureID;
  Shader *shader;

  void initRenderData();
  unsigned int loadCubemap(const std::vector<std::string> &faces);
};