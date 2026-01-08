#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <vector>

#include "Shader.h"
#include "WaveSimulator.h"

struct DebugVertex {
  glm::vec3 pos;
  glm::vec3 color;
};

class DebugVisualizer {
public:
  DebugVisualizer();
  ~DebugVisualizer();

  // 初始化渲染资源
  void init();

  // 处理输入（切换 Debug 模式）
  void processInput(GLFWwindow *window);

  // 渲染 Debug 视图
  void draw(const WaveSimulator &waveSim, const glm::mat4 &projection,
      const glm::mat4 &view, const glm::mat4 &model);

private:
  Shader *m_shader;
  unsigned int m_VAO;
  unsigned int m_VBO;

  bool m_showDebug;
  bool m_zPressed;  // 用于处理按键 toggle
};
