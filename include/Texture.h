#pragma once
#include <glad/glad.h>

#include <string>

class Texture {
public:
  Texture(const std::string &path);
  ~Texture();
  void bind(unsigned int unit);

private:
  unsigned int textureID;
  int width, height, nrChannels;
};