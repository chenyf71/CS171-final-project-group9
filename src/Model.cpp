#include "Model.h"

#include <iostream>

#include "tiny_obj_loader.h"

Model::Model() {}
Model::~Model() {
  if (VAO) glDeleteVertexArrays(1, &VAO);
  if (VBO) glDeleteBuffers(1, &VBO);
  if (EBO) glDeleteBuffers(1, &EBO);
}

bool Model::loadFromFile(const std::string &path) {
  tinyobj::attrib_t attrib;
  std::vector<tinyobj::shape_t> shapes;
  if (!tinyobj::LoadObj(attrib, shapes, path)) {
    std::cerr << "Model::loadFromFile failed to open: " << path << std::endl;
    return false;
  }

  // interleave position, normal, texcoord
  struct Vertex {
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
  };
  std::vector<Vertex> verts;
  std::vector<unsigned int> inds;

  size_t vcount = attrib.vertices.size() / 3;
  size_t ncount = attrib.normals.size() / 3;
  size_t tcount = attrib.texcoords.size() / 2;

  // tiny header already packed vertices/normals/texcoords in same order as
  // indices
  size_t total = attrib.vertices.size() / 3;  // number of packed vertices
  verts.reserve(total);
  for (size_t i = 0; i < total; ++i) {
    Vertex v{};
    v.px = attrib.vertices[i * 3 + 0];
    v.py = attrib.vertices[i * 3 + 1];
    v.pz = attrib.vertices[i * 3 + 2];
    if (i * 3 + 2 < attrib.normals.size()) {
      v.nx = attrib.normals[i * 3 + 0];
      v.ny = attrib.normals[i * 3 + 1];
      v.nz = attrib.normals[i * 3 + 2];
    } else {
      v.nx = 0;
      v.ny = 1;
      v.nz = 0;
    }
    if (i * 2 + 1 < attrib.texcoords.size()) {
      v.u = attrib.texcoords[i * 2 + 0];
      v.v = attrib.texcoords[i * 2 + 1];
    } else {
      v.u = 0;
      v.v = 0;
    }
    verts.push_back(v);
  }

  // indices from shapes[0]
  if (!shapes.empty()) {
    for (auto id : shapes[0].indices) inds.push_back(id);
  }
  indexCount = inds.size();

  // create GL buffers
  if (VAO == 0) glGenVertexArrays(1, &VAO);
  if (VBO == 0) glGenBuffers(1, &VBO);
  if (EBO == 0) glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(),
      GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, inds.size() * sizeof(unsigned int),
      inds.data(), GL_STATIC_DRAW);

  // layout: position(0), normal(1), texcoord(2)
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(
      0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, px));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(
      1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, nx));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(
      2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, u));

  glBindVertexArray(0);

  return true;
}

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

void Model::draw(Shader &shader) {
  if (!VAO) return;
  shader.use();
  glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
  model           = glm::rotate(model, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
  model           = glm::scale(model, glm::vec3(scale));
  shader.setMat4("model", model);
  glBindVertexArray(VAO);
  glDrawElements(GL_TRIANGLES, (GLsizei)indexCount, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}
