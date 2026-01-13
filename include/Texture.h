#pragma once
#include <glad/glad.h>
#include <string>

class Texture {
public:
  // 构造函数：传入图片路径自动加载
  Texture(const std::string &path);
  // 析构函数：自动释放纹理内存
  ~Texture();

  // 绑定到指定的纹理单元 (例如 0, 1, 2...)
  void bind(unsigned int unit);

private:
  unsigned int textureID;
  int width, height, nrChannels;
};