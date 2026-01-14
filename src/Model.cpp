#include "Model.h"

#include <iostream>

#include "tiny_obj_loader.h"

Model::Model() {}
Model::~Model() {
  if (VAO) glDeleteVertexArrays(1, &VAO);
  if (VBO) glDeleteBuffers(1, &VBO);
  if (EBO) glDeleteBuffers(1, &EBO);
  if (diffuseTexture) delete diffuseTexture;
}

bool Model::loadFromFile(const std::string &path) {
  tinyobj::attrib_t attrib;
  std::vector<tinyobj::shape_t> shapes;
  if (!tinyobj::LoadObj(attrib, shapes, path)) {
    std::cerr << "Model::loadFromFile failed to open: " << path << std::endl;
    return false;
  }

  // interleave position, normal, texcoord
  vertices.clear();
  indices.clear();

  size_t vcount = attrib.vertices.size() / 3;
  size_t ncount = attrib.normals.size() / 3;
  size_t tcount = attrib.texcoords.size() / 2;

  // tiny header already packed vertices/normals/texcoords in same order as
  // indices
  size_t total = attrib.vertices.size() / 3;  // number of packed vertices
  vertices.reserve(total);
  for (size_t i = 0; i < total; ++i) {
    Vertex v{};
    v.position.x = attrib.vertices[i * 3 + 0];
    v.position.y = attrib.vertices[i * 3 + 1];
    v.position.z = attrib.vertices[i * 3 + 2];
    if (i * 3 + 2 < attrib.normals.size()) {
      v.normal.x = attrib.normals[i * 3 + 0];
      v.normal.y = attrib.normals[i * 3 + 1];
      v.normal.z = attrib.normals[i * 3 + 2];
    } else {
      v.normal = glm::vec3(0, 1, 0);
    }
    if (i * 2 + 1 < attrib.texcoords.size()) {
      v.texCoords.x = attrib.texcoords[i * 2 + 0];
      v.texCoords.y = attrib.texcoords[i * 2 + 1];
    } else {
      v.texCoords = glm::vec2(0, 0);
    }
    vertices.push_back(v);
  }

  // indices from shapes[0]
  if (!shapes.empty()) {
    for (auto id : shapes[0].indices) indices.push_back(id);
  }
  indexCount = indices.size();

  // create GL buffers
  if (VAO == 0) glGenVertexArrays(1, &VAO);
  if (VBO == 0) glGenBuffers(1, &VBO);
  if (EBO == 0) glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
      vertices.data(), GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
      indices.data(), GL_STATIC_DRAW);

  // layout: position(0), normal(1), texcoord(2)
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
      (void *)offsetof(Vertex, position));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
      (void *)offsetof(Vertex, normal));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
      (void *)offsetof(Vertex, texCoords));

  glBindVertexArray(0);

  return true;
}

void Model::loadTexture(const std::string& path) {
    if (diffuseTexture) delete diffuseTexture;
    diffuseTexture = new Texture(path);
}

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

glm::mat4 Model::getModelMatrix() const {
  glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
  model           = glm::rotate(model, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
  model           = glm::scale(model, glm::vec3(scale));
  return model;
}

void Model::draw(Shader &shader) {
  if (!VAO) return;
  shader.use();
  glm::mat4 model = getModelMatrix();
  shader.setMat4("model", model);
  if (diffuseTexture) {
    glActiveTexture(GL_TEXTURE3); 
    diffuseTexture->bind(3); 
    shader.setInt("texture_diffuse", 3);
  }
  glBindVertexArray(VAO);
  glDrawElements(GL_TRIANGLES, (GLsizei)indexCount, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
  
  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_2D, 0);
}
