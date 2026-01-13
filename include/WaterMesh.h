#pragma once
#include <vector>

class WaterMesh {
public:
  WaterMesh(int size, float scale);
  ~WaterMesh();
  void draw();

private:
  unsigned int VAO, VBO, EBO;
  int indexCount;
  void setupMesh(int size, float scale);
};