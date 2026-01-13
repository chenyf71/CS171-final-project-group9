#include "WaterMesh.h"
#include <glad/glad.h>
#include <iostream>

WaterMesh::WaterMesh(int size, float scale) { setupMesh(size, scale); }

WaterMesh::~WaterMesh() {
  glDeleteVertexArrays(1, &VAO);
  glDeleteBuffers(1, &VBO);
  glDeleteBuffers(1, &EBO);
}

void WaterMesh::setupMesh(int size, float scale) {
  std::vector<float> vertices;
  std::vector<unsigned int> indices;

  float startX = -size * scale / 2.0f;
  float startZ = -size * scale / 2.0f;

  // 生成网格顶点 (x, 0, z)
  for (int z = 0; z <= size; ++z) {
    for (int x = 0; x <= size; ++x) {
      vertices.push_back(startX + x * scale);
      vertices.push_back(0.0f);
      vertices.push_back(startZ + z * scale);
    }
  }

  // 生成索引 (两个三角形组成一个Quad)
  for (int z = 0; z < size; ++z) {
    for (int x = 0; x < size; ++x) {
      int topleft = z * (size + 1) + x;
      int topright = topleft + 1;
      int bottomleft = (z + 1) * (size + 1) + x;
      int bottomright = bottomleft + 1;

      indices.push_back(topleft);
      indices.push_back(bottomleft);
      indices.push_back(topright);

      indices.push_back(topright);
      indices.push_back(bottomleft);
      indices.push_back(bottomright);
    }
  }
  indexCount = (int)indices.size();

  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), &vertices[0],
               GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
               &indices[0], GL_STATIC_DRAW);

  // 位置属性
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);

  glBindVertexArray(0);
}

void WaterMesh::draw() {
  glBindVertexArray(VAO);
  // 绘制线框方便调试，正式版可以去掉
  // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
  glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
  // glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  glBindVertexArray(0);
}