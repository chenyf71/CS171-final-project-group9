#include "DebugVisualizer.h"

#include <iostream>

const glm::vec3 line_color(1.0f, 0.0f, 0.0f);

DebugVisualizer::DebugVisualizer()
    : m_shader(nullptr),
      m_VAO(0),
      m_VBO(0),
      m_showDebug(false),
      m_zPressed(false) {}

DebugVisualizer::~DebugVisualizer() {
  if (m_shader) {
    delete m_shader;
  }
  if (m_VAO != 0) {
    glDeleteVertexArrays(1, &m_VAO);
    glDeleteBuffers(1, &m_VBO);
  }
}

void DebugVisualizer::init() {
  // 初始化 Debug Shader
  m_shader = new Shader("shaders/debug_vs.glsl", "shaders/debug_fs.glsl");

  // 初始化 VAO/VBO
  glGenVertexArrays(1, &m_VAO);
  glGenBuffers(1, &m_VBO);

  glBindVertexArray(m_VAO);
  glBindBuffer(GL_ARRAY_BUFFER, m_VBO);

  // 属性 0: Pos (vec3)
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(
      0, 3, GL_FLOAT, GL_FALSE, sizeof(DebugVertex), (void *)0);

  // 属性 1: Color (vec3)
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(DebugVertex),
      (void *)offsetof(DebugVertex, color));

  glBindVertexArray(0);
}

void DebugVisualizer::processInput(GLFWwindow *window) {
  if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS && !m_zPressed) {
    m_showDebug = !m_showDebug;
    m_zPressed  = true;
  }
  if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_RELEASE) {
    m_zPressed = false;
  }
}

void DebugVisualizer::draw(const WaveSimulator &waveSim,
    const glm::mat4 &projection, const glm::mat4 &view,
    const glm::mat4 &model) {
  if (!m_showDebug || !m_shader) return;

  m_shader->use();
  m_shader->setMat4("projection", projection);
  m_shader->setMat4("view", view);
  m_shader->setMat4("model", model);

  std::vector<DebugVertex> debugVertices;
  const auto &packets = waveSim.getPackets();
  debugVertices.reserve(packets.size() * 6);

  for (const auto &p : packets) {
    // 使用 y=0.5f 稍微高于水面
    glm::vec3 p1(p.p1.x, 0.5f, p.p1.y);
    glm::vec3 p2(p.p2.x, 0.5f, p.p2.y);

    // 颜色渐变: weight=1 -> 黄色(1,1,0), weight=0 -> 红色(1,0,0)
    glm::vec3 lineColor(1.0f, p.weight, 0.0f);

    // Direction vectors use (x, z) from vec2
    glm::vec3 dir1(p.dir1.x, 0.0f, p.dir1.y);
    glm::vec3 dir2(p.dir2.x, 0.0f, p.dir2.y);
    float dirLen = 0.5f;

    // 线段 1: p1 -> p2 (Color by Weight)
    debugVertices.push_back({p1, lineColor});
    debugVertices.push_back({p2, lineColor});

    // 线段 2: p1 -> p1 + dir1 (Red)
    debugVertices.push_back({p1 + dir1 * (dirLen / 2), line_color});
    debugVertices.push_back({p1 + dir1 * dirLen, line_color});

    // 线段 3: p2 -> p2 + dir2 (Red)
    debugVertices.push_back({p2 + dir2 * (dirLen / 2), line_color});
    debugVertices.push_back({p2 + dir2 * dirLen, line_color});
  }

  if (!debugVertices.empty()) {
    glBindVertexArray(m_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, debugVertices.size() * sizeof(DebugVertex),
        debugVertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_LINES, 0, (GLsizei)debugVertices.size());
  }

  glBindVertexArray(0);
}
